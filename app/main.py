"""Sprout Desk Buddy: Windows Companion App (pywebview + pystray)."""
from __future__ import annotations

import ctypes
import json
import os
import sys
import threading
import time
from pathlib import Path
from typing import Any, Callable

import pystray
import webview
from PIL import Image, ImageDraw

from api import APP_DIR, SproutApi

def _resource_root() -> Path:
    if getattr(sys, "frozen", False) and hasattr(sys, "_MEIPASS"):
        return Path(sys._MEIPASS)
    return APP_DIR

UI_INDEX = _resource_root() / "ui" / "index.html"


def create_sprout_tray_icon() -> Image.Image:
    """Draw a crisp 64x64 kawaii Sprout toadstool icon for the Windows system tray."""
    img = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # Soft dark moss badge circle
    d.ellipse((2, 2, 62, 62), fill=(36, 48, 40, 255), outline=(126, 172, 108, 255), width=2)
    # Stem
    d.rounded_rectangle((20, 32, 44, 54), radius=9, fill=(252, 241, 220, 255))
    # Cap
    d.ellipse((10, 12, 54, 40), fill=(224, 92, 86, 255))
    # Cream spots
    d.ellipse((18, 20, 26, 27), fill=(252, 243, 224, 255))
    d.ellipse((36, 18, 45, 25), fill=(252, 243, 224, 255))
    d.ellipse((28, 14, 34, 19), fill=(252, 243, 224, 255))
    # Eyes & blush
    d.ellipse((24, 40, 28, 44), fill=(46, 34, 32, 255))
    d.ellipse((36, 40, 40, 44), fill=(46, 34, 32, 255))
    d.ellipse((20, 44, 25, 47), fill=(245, 146, 152, 255))
    d.ellipse((39, 44, 44, 47), fill=(245, 146, 152, 255))
    return img


_SINGLE_INSTANCE_MUTEX = "Local\\SproutDeskBuddySingleInstance"
_SHOW_WINDOW_EVENT = "Local\\SproutDeskBuddyShowEvent"


def _acquire_single_instance_handles() -> tuple[int, int] | None:
    """Ensure only one Sprout tray instance runs on Windows; signal existing instance to restore."""
    if sys.platform != "win32":
        return (1, 1)
    try:
        kernel32 = ctypes.windll.kernel32
        handle = kernel32.CreateMutexW(None, False, _SINGLE_INSTANCE_MUTEX)
        already_running = (kernel32.GetLastError() == 183)  # ERROR_ALREADY_EXISTS
        ev_handle = kernel32.CreateEventW(None, False, False, _SHOW_WINDOW_EVENT)
        if already_running:
            if ev_handle:
                kernel32.SetEvent(ev_handle)
                kernel32.CloseHandle(ev_handle)
            if handle:
                kernel32.CloseHandle(handle)
            return None
        return (handle, ev_handle)
    except Exception:
        return (1, 1)


def main() -> None:
    _handles = _acquire_single_instance_handles()
    if _handles is None:
        return
    _mutex_handle, _show_event_handle = _handles
    start_minimized = "--minimized" in sys.argv
    exit_on_close = "--exit-on-close" in sys.argv
    api = SproutApi()
    window_ref: list[webview.Window] = []
    window_visible = {"flag": not start_minimized}
    quitting = {"flag": False}
    tray_ref: list[pystray.Icon] = []

    def push_to_ui(state: dict[str, Any]) -> None:
        if not window_ref or not window_visible["flag"]:
            return
        try:
            payload = json.dumps(state)
            window_ref[0].evaluate_js(f"window.onSproutState && window.onSproutState({payload});")
        except Exception:
            pass

    def notify_tray(title: str, message: str) -> None:
        if tray_ref:
            try:
                tray_ref[0].notify(message, title)
            except Exception:
                pass

    api.set_push_callback(push_to_ui)
    api.set_notify_callback(notify_tray)

    def show_window(*_args: Any) -> None:
        if window_ref:
            try:
                window_visible["flag"] = True
                api.set_ui_visible(True)
                window_ref[0].show()
                window_ref[0].restore()
                window_ref[0].evaluate_js("window.setPreviewPaused && window.setPreviewPaused(false);")
                push_to_ui(api.get_state())
                if sys.platform == "win32":
                    user32 = ctypes.windll.user32
                    hwnd = user32.FindWindowW(None, "Sprout: Cozy Desk Buddy")
                    if hwnd:
                        user32.ShowWindow(hwnd, 9)
                        user32.SetForegroundWindow(hwnd)
            except Exception:
                pass

    def _watch_show_event() -> None:
        if sys.platform != "win32" or not _show_event_handle:
            return
        kernel32 = ctypes.windll.kernel32
        while not quitting["flag"]:
            res = kernel32.WaitForSingleObject(_show_event_handle, 500)
            if res == 0 and not quitting["flag"]:
                show_window()

    def _release_single_instance_handles() -> None:
        if sys.platform != "win32":
            return
        try:
            kernel32 = ctypes.windll.kernel32
            if _show_event_handle:
                kernel32.CloseHandle(_show_event_handle)
            if _mutex_handle:
                kernel32.CloseHandle(_mutex_handle)
        except Exception:
            pass

    def quit_app(*_args: Any) -> None:
        quitting["flag"] = True

        def _force_exit_watchdog() -> None:
            time.sleep(2.5)
            _release_single_instance_handles()
            os._exit(0)

        threading.Thread(target=_force_exit_watchdog, daemon=True).start()
        try:
            api.stop()
        except Exception:
            pass
        if tray_ref:
            try:
                tray_ref[0].stop()
            except Exception:
                pass
        if window_ref:
            try:
                window_ref[0].destroy()
            except Exception:
                pass
        _release_single_instance_handles()

    api.set_quit_callback(quit_app)

    def run_tray_action(fn: Callable[[], dict[str, Any]]) -> None:
        threading.Thread(target=lambda: push_to_ui(fn()), daemon=True).start()

    def _cycle_view() -> dict[str, Any]:
        cur = api.transport.last_status.get("mode", "pet")
        nxt = "clock" if cur == "pet" else ("potions" if cur == "clock" else "pet")
        return api.set_mode(nxt)

    def _toggle_buzzer_mute() -> dict[str, Any]:
        cur = bool(api.transport.last_status.get("buzzer_muted"))
        return api.set_buzzer_muted(not cur)

    def setup_tray() -> None:
        menu = pystray.Menu(
            pystray.MenuItem("Open Sprout", show_window, default=True),
            pystray.MenuItem("Pet Sprout", lambda *_: run_tray_action(api.pet_sprout)),
            pystray.MenuItem("Give Treat", lambda *_: run_tray_action(api.give_treat)),
            pystray.MenuItem("Play Cute Chirp / Sing", lambda *_: run_tray_action(api.sing_sprout)),
            pystray.MenuItem("Start 25m Focus", lambda *_: run_tray_action(lambda: api.start_timer(25, "Focus"))),
            pystray.MenuItem("Send Tea Break", lambda *_: run_tray_action(lambda: api.send_note("Cozy tea break time!", 15, "note"))),
            pystray.MenuItem("Switch View (Pet / Clock / Potions)", lambda *_: run_tray_action(_cycle_view)),
            pystray.MenuItem(
                "Silence / Unmute Cube Beeper",
                lambda *_: run_tray_action(_toggle_buzzer_mute),
                checked=lambda _item: bool(api.transport.last_status.get("buzzer_muted")),
            ),
            pystray.MenuItem(
                "Tuck In / Wake Up",
                lambda *_: run_tray_action(lambda: api.set_sleep(
                    not bool(api.transport.last_status.get("sleeping"))
                )),
            ),
            pystray.Menu.SEPARATOR,
            pystray.MenuItem("Quit Sprout", quit_app),
        )
        icon = pystray.Icon("SproutDeskBuddy", create_sprout_tray_icon(), "Sprout Desk Buddy", menu)
        tray_ref.append(icon)
        icon.run()

    window = webview.create_window(
        title="Sprout: Cozy Desk Buddy",
        url=UI_INDEX.as_uri(),
        js_api=api,
        width=1040,
        height=740,
        min_size=(860, 620),
        background_color="#181f1b",
        hidden=start_minimized,
    )
    window_ref.append(window)

    def on_closing() -> bool:
        if not quitting["flag"] and api.minimize_to_tray and not exit_on_close:
            window_visible["flag"] = False
            api.set_ui_visible(False)

            def _hide_to_tray() -> None:
                time.sleep(0.03)
                if window_visible["flag"] or quitting["flag"]:
                    return
                try:
                    window.hide()
                except Exception:
                    pass
                try:
                    window.evaluate_js("window.setPreviewPaused && window.setPreviewPaused(true);")
                except Exception:
                    pass

            threading.Thread(target=_hide_to_tray, daemon=True).start()
            return False  # Cancel close and keep running in system tray

        quitting["flag"] = True

        def _shutdown_bg() -> None:
            try:
                api.stop()
            except Exception:
                pass
            if tray_ref:
                try:
                    tray_ref[0].stop()
                except Exception:
                    pass

        threading.Thread(target=_shutdown_bg, daemon=True).start()
        return True

    window.events.closing += on_closing

    def on_loaded() -> None:
        api.set_ui_visible(not start_minimized)
        if start_minimized:
            try:
                window.evaluate_js("window.setPreviewPaused && window.setPreviewPaused(true);")
            except Exception:
                pass
        api.start()
        threading.Thread(target=setup_tray, daemon=True).start()
        threading.Thread(target=_watch_show_event, daemon=True).start()

    webview.start(func=on_loaded, gui="edgechromium", debug=False)


if __name__ == "__main__":
    main()
