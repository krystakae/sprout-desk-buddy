"""Lightweight Windows WinRT 'Now Playing' reader (Spotify, YouTube, Apple Music, etc.)."""
from __future__ import annotations

import asyncio
from typing import Any


async def _query_media_async() -> dict[str, Any]:
    from winrt.windows.media.control import (
        GlobalSystemMediaTransportControlsSessionManager as SessionManager,
        GlobalSystemMediaTransportControlsSessionPlaybackStatus as PlaybackStatus,
    )

    mgr = await SessionManager.request_async()
    session = mgr.get_current_session()
    if session is None:
        return {"playing": False, "title": "", "artist": ""}

    pb = session.get_playback_info()
    playing = bool(pb and pb.playback_status == PlaybackStatus.PLAYING)
    props = await session.try_get_media_properties_async()
    title = (props.title or "").strip() if props else ""
    artist = (props.artist or "").strip() if props else ""
    return {
        "playing": playing and bool(title),
        "title": title[:60],
        "artist": artist[:44],
    }


def get_now_playing() -> dict[str, Any]:
    """Synchronously fetch current Windows playing track; returns empty if unavailable."""
    try:
        return asyncio.run(_query_media_async())
    except Exception:
        return {"playing": False, "title": "", "artist": ""}
