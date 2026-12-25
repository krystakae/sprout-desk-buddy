"""Lightweight Windows WinRT 'Now Playing' reader (Spotify, YouTube, Apple Music, etc.)."""
from __future__ import annotations

import asyncio
import threading
from typing import Any

_media_lock = threading.Lock()
_media_loop: asyncio.AbstractEventLoop | None = None
_cached_mgr: Any = None
_playback_playing_val: Any = None


def _ensure_loop() -> asyncio.AbstractEventLoop:
    global _media_loop
    if _media_loop is None or _media_loop.is_closed():
        _media_loop = asyncio.new_event_loop()
    return _media_loop


async def _query_media_async() -> dict[str, Any]:
    global _cached_mgr, _playback_playing_val
    if _cached_mgr is None or _playback_playing_val is None:
        from winrt.windows.media.control import (
            GlobalSystemMediaTransportControlsSessionManager as SessionManager,
            GlobalSystemMediaTransportControlsSessionPlaybackStatus as PlaybackStatus,
        )
        _playback_playing_val = PlaybackStatus.PLAYING
        _cached_mgr = await SessionManager.request_async()

    session = _cached_mgr.get_current_session()
    if session is None:
        return {"playing": False, "title": "", "artist": ""}

    pb = session.get_playback_info()
    playing = bool(pb and pb.playback_status == _playback_playing_val)
    props = await session.try_get_media_properties_async()
    title = (props.title or "").strip() if props else ""
    artist = (props.artist or "").strip() if props else ""
    return {
        "playing": playing and bool(title),
        "title": title[:60],
        "artist": artist[:44],
    }


def get_now_playing() -> dict[str, Any]:
    """Synchronously fetch current Windows playing track using a persistent event loop."""
    global _cached_mgr
    with _media_lock:
        try:
            loop = _ensure_loop()
            return loop.run_until_complete(_query_media_async())
        except Exception:
            # Clear cached WinRT manager so it self-heals on next poll
            _cached_mgr = None
            return {"playing": False, "title": "", "artist": ""}
