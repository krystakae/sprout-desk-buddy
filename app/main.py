"""Sprout Desk Buddy: Windows Companion App (pywebview + pystray)."""
from __future__ import annotations

import json
import sys
import threading
from pathlib import Path
from typing import Any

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


def main() -> None:
    start_minimized = "--minimized" in sys.argv
    api = SproutApi()
    window_ref: list[webview.Window] = []
    quitting = {"flag": False}
    tray_ref: list[pystray.Icon] = []

    def push_to_ui(state: dict[str, Any]) -> None:
        if not window_ref:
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
                window_ref[0].show()
                window_ref[0].restore()
            except Exception:
                pass

    def quit_app(*_args: Any) -> None:
        quitting["flag"] = True
        api.stop()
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

    api.set_quit_callback(quit_app)

    def setup_tray() -> None:
        menu = pystray.Menu(
            pystray.MenuItem("Open Sprout", show_window, default=True),
            pystray.MenuItem("Pet Sprout", lambda *_: api.pet_sprout()),
            pystray.MenuItem(
                "Toggle Sprout / Clock",
                lambda *_: api.set_mode(
                    "pet" if api.transport.last_status.get("mode") == "clock" else "clock"
                ),
            ),
            pystray.MenuItem(
                "Tuck In / Wake Up",
                lambda *_: api.set_sleep(not bool(api.transport.last_status.get("sleeping"))),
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
        if not quitting["flag"] and api.minimize_to_tray:
            window.hide()
            return False  # Keep running in system tray
        quitting["flag"] = True
        api.stop()
        if tray_ref:
            try:
                tray_ref[0].stop()
            except Exception:
                pass
        return True

    window.events.closing += on_closing

    def on_loaded() -> None:
        api.start()
        threading.Thread(target=setup_tray, daemon=True).start()

    webview.start(func=on_loaded, gui="edgechromium", debug=False)


if __name__ == "__main__":
    main()
