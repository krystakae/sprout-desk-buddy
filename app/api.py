"""Backend API bridge for the Sprout Windows Companion App."""
from __future__ import annotations

import datetime
import json
import logging
from logging.handlers import RotatingFileHandler
import os
import shutil
import sys
import tempfile
import threading
import time
import unicodedata
import uuid
import webbrowser
import winreg
from pathlib import Path
from typing import Any, Callable

import requests

from media_sync import get_now_playing
from transport import SproutTransport
from updater import (
    APP_VERSION,
    GITHUB_REPO,
    apply_windows_exe_update,
    check_latest_release,
    download_file,
    flash_merged_firmware_usb,
    list_serial_ports,
)

APP_DIR = Path(__file__).resolve().parent
PROJECT_DIR = APP_DIR.parent
APPDATA_DIR = Path(os.environ.get("APPDATA") or str(Path.home())) / "SproutDeskBuddy"
APPDATA_DIR.mkdir(parents=True, exist_ok=True)
LOG_PATH = APPDATA_DIR / "sprout.log"
SETTINGS_PATH = APPDATA_DIR / "user_settings.json"
LEGACY_SETTINGS_PATH = APP_DIR / "user_settings.json"


def _configure_logging() -> logging.Logger:
    root = logging.getLogger("sprout")
    if not any(isinstance(h, RotatingFileHandler) for h in root.handlers):
        root.setLevel(logging.INFO)
        handler = RotatingFileHandler(
            LOG_PATH, maxBytes=262144, backupCount=2, encoding="utf-8"
        )
        handler.setFormatter(logging.Formatter("%(asctime)s [%(levelname)s] %(name)s: %(message)s"))
        root.addHandler(handler)
    return logging.getLogger("sprout.api")


log = _configure_logging()
if not SETTINGS_PATH.exists() and LEGACY_SETTINGS_PATH.exists():
    try:
        shutil.copy2(LEGACY_SETTINGS_PATH, SETTINGS_PATH)
    except Exception:
        pass

FIRMWARE_BIN_PATH = PROJECT_DIR / "firmware" / ".pio" / "build" / "nmtv154" / "firmware.bin"
MERGED_BIN_PATH = PROJECT_DIR / "dist" / "sprout-firmware-merged.bin"
RUN_REG_PATH = r"Software\Microsoft\Windows\CurrentVersion\Run"
RUN_REG_NAME = "SproutDeskBuddy"

DEFAULT_SETTINGS: dict[str, Any] = {
    "ui_theme": "dark",
    "minimize_to_tray": True,
    "win_notifications": True,
    "now_playing_enabled": True,
    "manual_ip": "",
    "last_wifi_ip": "",
    "city": "",
    "lat": None,
    "lon": None,
    "nudge_enabled": False,
    "nudge_interval_min": 60,
    "nudge_kind": "alternate",  # "hydrate" | "stretch" | "alternate"
    "reminders": [],            # [{id, time: "09:00", text: "...", enabled: True, last_fired_date: ""}]
}


def _sanitize_ascii(text: str, max_len: int) -> str:
    """Normalize text to printable ASCII so TFT_eSPI Font 2 never draws garbled glyphs."""
    s = str(text or "")
    s = (
        s.replace("\u2018", "'")
         .replace("\u2019", "'")
         .replace("\u201c", '"')
         .replace("\u201d", '"')
         .replace("\u2014", "-")
         .replace("\u2013", "-")
         .replace("\u2665", "<3")
         .replace("\u2764", "<3")
         .replace("\U0001f496", "<3")
    )
    s = unicodedata.normalize("NFKD", s)
    cleaned = "".join(
        ch if 32 <= ord(ch) <= 126 else (" " if ch in "\r\n\t" else "")
        for ch in s
    )
    return " ".join(cleaned.split())[:max_len]


def _local_tz_offset_seconds() -> int:
    try:
        off = datetime.datetime.now().astimezone().utcoffset()
        if off is not None:
            return int(off.total_seconds())
    except Exception:
        pass
    if time.daylight and time.localtime().tm_isdst > 0:
        return -time.altzone
    return -time.timezone


def _get_startup_command() -> str:
    if getattr(sys, "frozen", False):
        return f'"{sys.executable}" --minimized'
    launcher = PROJECT_DIR / "Launch Sprout.vbs"
    if launcher.exists():
        return f'wscript.exe "{launcher}" --minimized'
    pythonw = Path(sys.executable).with_name("pythonw.exe")
    exe = pythonw if pythonw.exists() else Path(sys.executable)
    return f'"{exe}" "{APP_DIR / "main.py"}" --minimized'


def _wmo_short_label(code: int) -> tuple[str, str]:
    if code in (0, 1):
        return ("☀", "Sunny")
    if code == 2:
        return ("⛅", "Partly Cloudy")
    if code in (3, 45, 48):
        return ("☁", "Cloudy")
    if (51 <= code <= 67) or (80 <= code <= 82):
        return ("🌧", "Rain")
    if (71 <= code <= 77) or (85 <= code <= 86):
        return ("❄", "Snow")
    if code >= 95:
        return ("⚡", "Storm")
    return ("⛅", "Cloudy")


class SproutApi:
    """Exposed to pywebview JS as `window.pywebview.api`."""

    def __init__(
        self,
        on_push_state: Callable[[dict[str, Any]], None] | None = None,
        on_notify: Callable[[str, str], None] | None = None,
    ) -> None:
        self.transport = SproutTransport()
        self._on_push_state = on_push_state
        self._on_notify = on_notify
        self._settings_lock = threading.RLock()
        self._settings = self._load_settings()
        self.transport.set_manual_ip(self._settings.get("manual_ip", ""))
        self.transport.set_last_wifi_ip(self._settings.get("last_wifi_ip", ""))
        self.transport.set_on_wifi_ip(self._on_wifi_ip_learned)
        self.transport.set_event_callback(self._on_device_event)

        self._stop_event = threading.Event()
        self._ota_pause = threading.Event()
        self._weather_busy = threading.Event()
        self._bg_thread: threading.Thread | None = None
        self._cached_usb_ports: list[dict[str, Any]] = list_serial_ports()
        self._last_usb_list_ts: float = time.monotonic()
        self._cached_startup_enabled: bool = self._is_startup_enabled()
        log.info("SproutApi initialized (v%s)", APP_VERSION)
        self._last_time_sync: float = 0.0
        self._last_weather_push: float = 0.0
        self._last_media_poll: float = 0.0
        self._last_nudge_ts: float = time.monotonic()
        self._nudge_toggle: bool = False
        self._cached_weather: dict[str, Any] | None = None
        self._forecast: list[dict[str, Any]] = []
        self._last_alert_notified: str = ""
        self._last_media_sent: tuple[bool, str, str] = (False, "", "")
        self._current_media: dict[str, Any] = {"playing": False, "title": "", "artist": ""}
        self._release_info: dict[str, Any] = {
            "ok": True,
            "current_version": APP_VERSION,
            "latest_version": APP_VERSION,
            "update_available": False,
            "is_installed_exe": bool(getattr(sys, "frozen", False)),
        }
        self._on_quit_app: Callable[[], None] | None = None

    def set_push_callback(self, cb: Callable[[dict[str, Any]], None]) -> None:
        self._on_push_state = cb

    def set_notify_callback(self, cb: Callable[[str, str], None]) -> None:
        self._on_notify = cb

    def set_quit_callback(self, cb: Callable[[], None]) -> None:
        self._on_quit_app = cb

    def _notify_windows(self, title: str, message: str) -> None:
        if not self._settings.get("win_notifications", True):
            return
        if self._on_notify:
            try:
                self._on_notify(title, message)
            except Exception:
                pass

    def start(self) -> None:
        self.transport.start_mdns()
        self._stop_event.clear()
        self._bg_thread = threading.Thread(target=self._background_loop, daemon=True)
        self._bg_thread.start()
        # Check GitHub Releases quietly once shortly after launch
        threading.Thread(target=self._startup_release_check, daemon=True).start()

    def _startup_release_check(self) -> None:
        time.sleep(2.5)
        info = check_latest_release()
        if info.get("ok"):
            self._release_info = info
            if info.get("update_available"):
                self._notify_windows(
                    f"Sprout v{info['latest_version']} Available!",
                    "Open Sprout and click Update & Restart to upgrade.",
                )
            self._emit_snapshot()

    def stop(self) -> None:
        self._stop_event.set()
        self.transport.stop()

    def _load_settings(self) -> dict[str, Any]:
        data = dict(DEFAULT_SETTINGS)
        if SETTINGS_PATH.exists():
            try:
                loaded = json.loads(SETTINGS_PATH.read_text(encoding="utf-8"))
                if isinstance(loaded, dict):
                    data.update(loaded)
            except Exception:
                pass
        if not isinstance(data.get("reminders"), list):
            data["reminders"] = []
        return data

    def _save_settings(self) -> None:
        with self._settings_lock:
            try:
                tmp_path = SETTINGS_PATH.with_suffix(".tmp")
                tmp_path.write_text(json.dumps(self._settings, indent=2), encoding="utf-8")
                os.replace(tmp_path, SETTINGS_PATH)
            except Exception as exc:
                log.warning("Failed to save settings atomically: %s", exc)

    @property
    def minimize_to_tray(self) -> bool:
        return bool(self._settings.get("minimize_to_tray", True))

    def _on_wifi_ip_learned(self, ip: str) -> None:
        if ip and self._settings.get("last_wifi_ip") != ip:
            self._settings["last_wifi_ip"] = ip
            self._save_settings()
            log.info("Saved last working Wi-Fi IP: %s", ip)

    def _weather_worker(self) -> None:
        try:
            res = self._fetch_and_push_weather()
            if res is not None:
                self._last_weather_push = time.monotonic()
                self._emit_snapshot()
            else:
                # Retry in ~60 seconds instead of waiting full 5 minutes
                self._last_weather_push = time.monotonic() - 240.0
        except Exception as exc:
            log.warning("Weather worker error: %s", exc)
            self._last_weather_push = time.monotonic() - 240.0
        finally:
            self._weather_busy.clear()

    def _on_device_event(self, ev: dict[str, Any]) -> None:
        ev_name = ev.get("event")
        if ev_name == "timer_done":
            self._notify_windows("Sprout Focus Complete!", "Great job! Time for a little breather.")
        self._emit_snapshot(extra_event=ev_name)

    def _emit_snapshot(self, extra_event: str | None = None) -> None:
        if not self._on_push_state:
            return
        snap = self.get_state()
        if extra_event:
            snap["recent_event"] = extra_event
        try:
            self._on_push_state(snap)
        except Exception:
            pass

    def _background_loop(self) -> None:
        while not self._stop_event.is_set():
            if self._ota_pause.is_set():
                self._stop_event.wait(0.5)
                continue

            was_connected = self.transport.connection_info["connected"]
            status = self.transport.poll_events_and_status()
            is_connected = self.transport.connection_info["connected"]

            now = time.monotonic()

            # Check scheduled daily reminders even if cube reconnects moments later
            self._check_daily_reminders(is_connected)

            if is_connected:
                if not was_connected:
                    # Force re-sync of currently playing music after reconnect or cube reboot
                    self._last_media_sent = (False, "", "")
                # Sync PC local time right on connect and every 30 minutes
                if (not was_connected) or (now - self._last_time_sync > 1800):
                    self._sync_time_to_cube()
                    self._last_time_sync = now

                # Push Open-Meteo weather + 3-day forecast + NWS severe alerts asynchronously every 5 minutes
                if self._settings.get("lat") is not None and self._settings.get("lon") is not None:
                    if (not was_connected) or (now - self._last_weather_push > 300):
                        if not self._weather_busy.is_set():
                            self._weather_busy.set()
                            self._last_weather_push = now
                            threading.Thread(target=self._weather_worker, daemon=True).start()

                # Poll Windows Now Playing every ~3 seconds
                if now - self._last_media_poll >= 3.0:
                    self._last_media_poll = now
                    self._sync_now_playing()

                # Check gentle hydration / stretch nudge scheduler
                self._maybe_send_scheduled_nudge(now)

            if status is not None or (was_connected != is_connected):
                self._emit_snapshot()

            self._stop_event.wait(2.0)

    def _sync_time_to_cube(self) -> None:
        self.transport.send_command({
            "cmd": "set_time",
            "epoch": int(time.time()),
            "tz_offset": _local_tz_offset_seconds(),
        })

    def _sync_now_playing(self) -> None:
        if not self._settings.get("now_playing_enabled", True):
            if self._last_media_sent[0]:
                self._last_media_sent = (False, "", "")
                self._current_media = {"playing": False, "title": "", "artist": ""}
                self.transport.send_command({"cmd": "now_playing", "playing": False, "title": "", "artist": ""})
            return

        info = get_now_playing()
        self._current_media = info
        title_ascii = _sanitize_ascii(str(info["title"]), 60)
        artist_ascii = _sanitize_ascii(str(info["artist"]), 44)
        sig = (bool(info["playing"]), title_ascii, artist_ascii)
        if sig != self._last_media_sent:
            self._last_media_sent = sig
            self.transport.send_command({
                "cmd": "now_playing",
                "playing": sig[0],
                "title": sig[1],
                "artist": sig[2],
            })

    def _fetch_open_meteo(self, lat: float, lon: float) -> dict[str, Any] | None:
        try:
            r = requests.get(
                "https://api.open-meteo.com/v1/forecast",
                params={
                    "latitude": lat,
                    "longitude": lon,
                    "current": "temperature_2m,weather_code,wind_speed_10m",
                    "daily": "weather_code,temperature_2m_max,temperature_2m_min",
                    "forecast_days": 3,
                    "timezone": "auto",
                },
                timeout=6.0,
            )
            if r.status_code == 200:
                body = r.json()
                cur = body.get("current", {})
                daily = body.get("daily", {})
                dates = daily.get("time") or []
                codes = daily.get("weather_code") or []
                highs = daily.get("temperature_2m_max") or []
                lows = daily.get("temperature_2m_min") or []
                fc: list[dict[str, Any]] = []
                for idx in range(min(3, len(dates), len(codes), len(highs), len(lows))):
                    try:
                        dt = datetime.date.fromisoformat(dates[idx])
                        day_name = "Today" if idx == 0 else dt.strftime("%a")
                    except Exception:
                        day_name = dates[idx]
                    icon, lbl = _wmo_short_label(int(codes[idx]))
                    fc.append({
                        "day": day_name,
                        "icon": icon,
                        "label": lbl,
                        "high_c": float(highs[idx]),
                        "low_c": float(lows[idx]),
                    })
                self._forecast = fc

                if "temperature_2m" in cur and "weather_code" in cur:
                    self._cached_weather = {
                        "temp_c": float(cur["temperature_2m"]),
                        "weather_code": int(cur["weather_code"]),
                        "wind_kmh": float(cur.get("wind_speed_10m", 0.0)),
                    }
                    return self._cached_weather
        except Exception:
            pass
        return None

    def _fetch_nws_alert(self, lat: float, lon: float) -> tuple[str, str]:
        """Query free official US National Weather Service active alerts for lat/lon (no API key)."""
        try:
            r = requests.get(
                "https://api.weather.gov/alerts/active",
                params={"point": f"{lat:.4f},{lon:.4f}"},
                headers={"User-Agent": f"SproutDeskBuddy/{APP_VERSION} (local-desktop-companion)", "Accept": "application/geo+json"},
                timeout=6.0,
            )
            if r.status_code != 200:
                return ("none", "")
            features = r.json().get("features") or []
            best_kind = "none"
            best_title = ""
            priority = {"none": 0, "windy": 1, "storm": 2, "tornado": 3}
            for feat in features:
                ev = str((feat.get("properties") or {}).get("event") or "").strip()
                ev_l = ev.lower()
                kind = "none"
                if "tornado" in ev_l:
                    kind = "tornado"
                elif "thunderstorm" in ev_l or "severe" in ev_l or "squall" in ev_l:
                    kind = "storm"
                elif "wind" in ev_l or "gale" in ev_l:
                    kind = "windy"
                if priority[kind] > priority[best_kind]:
                    best_kind = kind
                    best_title = _sanitize_ascii(ev, 36)
            return (best_kind, best_title)
        except Exception:
            return ("none", "")

    def _fetch_and_push_weather(self) -> dict[str, Any] | None:
        lat = self._settings.get("lat")
        lon = self._settings.get("lon")
        city = self._settings.get("city", "")
        if lat is None or lon is None:
            return None
        w = self._fetch_open_meteo(float(lat), float(lon))
        alert_kind, alert_title = self._fetch_nws_alert(float(lat), float(lon))

        # Send a gentle Windows tray alert when a NEW severe weather alert activates!
        alert_sig = f"{alert_kind}:{alert_title}" if alert_kind != "none" else ""
        if alert_sig and alert_sig != self._last_alert_notified:
            self._last_alert_notified = alert_sig
            self._notify_windows(f"NWS Weather Alert ({city or 'Local'})", alert_title or alert_kind.title())
        elif not alert_sig:
            self._last_alert_notified = ""

        payload: dict[str, Any] = {
            "cmd": "set_weather",
            "city": city,
            "lat": float(lat),
            "lon": float(lon),
            "alert": alert_kind,
            "alert_title": alert_title,
        }
        if w:
            payload["temp_c"] = w["temp_c"]
            payload["weather_code"] = w["weather_code"]
            payload["wind_kmh"] = w["wind_kmh"]
        res = self.transport.send_command(payload)
        return res if w is not None else None

    def _check_daily_reminders(self, is_connected: bool) -> None:
        now_dt = datetime.datetime.now()
        today = now_dt.strftime("%Y-%m-%d")
        cur_hhmm = now_dt.strftime("%H:%M")
        changed = False
        for rem in self._settings.get("reminders", []):
            if not rem.get("enabled", True):
                continue
            if rem.get("time") == cur_hhmm and rem.get("last_fired_date") != today:
                rem["last_fired_date"] = today
                changed = True
                text = str(rem.get("text") or "Reminder!").strip()
                if is_connected:
                    self.transport.send_command({"cmd": "say", "text": _sanitize_ascii(text, 100), "seconds": 25, "kind": "note"})
                self._notify_windows("Sprout Reminder", text)
        if changed:
            self._save_settings()
            self._emit_snapshot()

    def _maybe_send_scheduled_nudge(self, now: float) -> None:
        if not self._settings.get("nudge_enabled", False):
            self._last_nudge_ts = now
            return
        st = self.transport.last_status
        if st.get("sleeping"):
            return
        interval_sec = max(5, int(self._settings.get("nudge_interval_min", 60))) * 60
        if now - self._last_nudge_ts >= interval_sec:
            self._last_nudge_ts = now
            kind_pref = self._settings.get("nudge_kind", "alternate")
            if kind_pref == "alternate":
                self._nudge_toggle = not self._nudge_toggle
                kind = "hydrate" if self._nudge_toggle else "stretch"
            else:
                kind = kind_pref
            msg = "Time for a sip of water!" if kind == "hydrate" else "Roll your shoulders & stretch!"
            self.transport.send_command({"cmd": "say", "text": msg, "seconds": 16, "kind": kind})

    # --- Public methods callable from JS UI ---

    def get_state(self) -> dict[str, Any]:
        now_mono = time.monotonic()
        if now_mono - self._last_usb_list_ts >= 15.0:
            self._cached_usb_ports = list_serial_ports()
            self._last_usb_list_ts = now_mono
        with self._settings_lock:
            settings_copy = dict(self._settings)
        return {
            "app_version": APP_VERSION,
            "github_repo": GITHUB_REPO,
            "connection": self.transport.connection_info,
            "device": self.transport.last_status,
            "settings": settings_copy,
            "forecast": list(self._forecast),
            "now_playing": dict(self._current_media),
            "release": dict(self._release_info),
            "usb_ports": list(self._cached_usb_ports),
            "ota_bin_exists": FIRMWARE_BIN_PATH.exists() or bool(self._release_info.get("fw_ota_url")),
            "start_with_windows": self._cached_startup_enabled,
        }

    def reconnect(self) -> dict[str, Any]:
        self.transport.clear_probed_ports()
        self._cached_usb_ports = list_serial_ports()
        self._last_usb_list_ts = time.monotonic()
        self.transport.ensure_connected()
        if self.transport.connection_info["connected"]:
            self._sync_time_to_cube()
            self.transport.send_command({"cmd": "get_status"})
        return self.get_state()

    def pet_sprout(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "pet"})
        return self.get_state()

    def set_mode(self, mode: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_mode", "mode": mode})
        return self.get_state()

    def set_theme(self, theme: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_theme", "theme": theme})
        return self.get_state()

    def set_mood(self, mood: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_mood", "mood": mood})
        return self.get_state()

    def set_time_preview(self, time_preview: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_time_preview", "time_preview": time_preview})
        return self.get_state()

    def set_accessory(self, accessory: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_accessory", "accessory": accessory})
        return self.get_state()

    def start_timer(self, minutes: int, label: str = "Focus") -> dict[str, Any]:
        secs = max(10, min(7200, int(minutes) * 60))
        self.transport.send_command({"cmd": "timer", "action": "start", "seconds": secs, "label": _sanitize_ascii(label, 18) or "Focus"})
        return self.get_state()

    def pause_timer(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "timer", "action": "pause"})
        return self.get_state()

    def stop_timer(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "timer", "action": "stop"})
        return self.get_state()

    def set_sleep(self, sleeping: bool) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_sleep", "sleeping": bool(sleeping)})
        return self.get_state()

    def set_brightness(self, value: int, night_dim: int) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_brightness",
            "value": int(value),
            "night_dim": int(night_dim),
        })
        return self.get_state()

    def set_rotation(self, rotation: int) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_rotation", "rotation": int(rotation)})
        return self.get_state()

    def set_units(self, use_24h: bool, use_celsius: bool) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_units",
            "use_24h": bool(use_24h),
            "use_celsius": bool(use_celsius),
        })
        return self.get_state()

    def set_schedule(self, wake_min: int, sleep_min: int, auto_sleep: bool) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_schedule",
            "wake_min": int(wake_min),
            "sleep_min": int(sleep_min),
            "auto_sleep": bool(auto_sleep),
        })
        return self.get_state()

    def send_note(self, text: str, seconds: int = 12, kind: str = "note") -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "say",
            "text": _sanitize_ascii(text, 110),
            "seconds": int(seconds),
            "kind": kind,
        })
        return self.get_state()

    def clear_note(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "say", "text": "", "seconds": 0})
        return self.get_state()

    def add_reminder(self, time_str: str, text: str) -> dict[str, Any]:
        clean_t = str(time_str).strip()
        clean_txt = str(text).strip()[:90]
        if clean_t and clean_txt:
            self._settings["reminders"].append({
                "id": uuid.uuid4().hex[:8],
                "time": clean_t,
                "text": clean_txt,
                "enabled": True,
                "last_fired_date": "",
            })
            self._settings["reminders"].sort(key=lambda r: r.get("time", ""))
            self._save_settings()
        return self.get_state()

    def toggle_reminder(self, rid: str, enabled: bool) -> dict[str, Any]:
        for rem in self._settings.get("reminders", []):
            if rem.get("id") == rid:
                rem["enabled"] = bool(enabled)
        self._save_settings()
        return self.get_state()

    def delete_reminder(self, rid: str) -> dict[str, Any]:
        self._settings["reminders"] = [r for r in self._settings.get("reminders", []) if r.get("id") != rid]
        self._save_settings()
        return self.get_state()

    def save_nudge_settings(self, enabled: bool, interval_min: int, kind: str) -> dict[str, Any]:
        self._settings["nudge_enabled"] = bool(enabled)
        self._settings["nudge_interval_min"] = max(5, int(interval_min))
        self._settings["nudge_kind"] = kind
        self._last_nudge_ts = time.monotonic()
        self._save_settings()
        return self.get_state()

    def test_nudge(self, kind: str = "hydrate") -> dict[str, Any]:
        msg = "Time for a sip of water!" if kind == "hydrate" else "Roll your shoulders & stretch!"
        return self.send_note(msg, seconds=14, kind=kind)

    def set_ui_theme(self, theme: str) -> dict[str, Any]:
        self._settings["ui_theme"] = "light" if theme == "light" else "dark"
        self._save_settings()
        return self.get_state()

    def set_minimize_to_tray(self, enabled: bool) -> dict[str, Any]:
        self._settings["minimize_to_tray"] = bool(enabled)
        self._save_settings()
        return self.get_state()

    def set_windows_notifications(self, enabled: bool) -> dict[str, Any]:
        self._settings["win_notifications"] = bool(enabled)
        self._save_settings()
        return self.get_state()

    def set_now_playing_enabled(self, enabled: bool) -> dict[str, Any]:
        self._settings["now_playing_enabled"] = bool(enabled)
        self._save_settings()
        self._sync_now_playing()
        return self.get_state()

    def set_manual_ip(self, ip: str) -> dict[str, Any]:
        self._settings["manual_ip"] = ip.strip()
        self._save_settings()
        self.transport.set_manual_ip(ip.strip())
        self.transport.ensure_connected()
        return self.get_state()

    def setup_wifi(self, ssid: str, password: str) -> dict[str, Any]:
        resp = self.transport.send_command(
            {"cmd": "wifi_setup", "ssid": ssid.strip(), "password": password},
            timeout=16.0,
        )
        state = self.get_state()
        state["wifi_setup_result"] = resp or {"connected": False, "error": "No response from cube"}
        return state

    def check_updates(self) -> dict[str, Any]:
        info = check_latest_release()
        if info.get("ok"):
            self._release_info = info
        state = self.get_state()
        state["update_check"] = info
        return state

    def install_app_update(self) -> dict[str, Any]:
        info = self._release_info
        if not info.get("exe_url"):
            info = check_latest_release()
            if info.get("ok"):
                self._release_info = info
        if not getattr(sys, "frozen", False):
            url = info.get("release_url") or f"https://github.com/{GITHUB_REPO}/releases"
            webbrowser.open(url)
            return {"ok": True, "message": "Opened GitHub Releases in your browser!"}
        res = apply_windows_exe_update(str(info.get("exe_url") or ""))
        if res.get("ok") and res.get("restarting") and self._on_quit_app:
            threading.Timer(0.6, self._on_quit_app).start()
        return res

    def refresh_usb_ports(self) -> dict[str, Any]:
        self._cached_usb_ports = list_serial_ports()
        self._last_usb_list_ts = time.monotonic()
        return self.get_state()

    def flash_cube_first_time(self, port: str, no_reset: bool = True) -> dict[str, Any]:
        """Built-in first-time USB flasher: downloads merged firmware from GitHub (or local) and flashes via esptool."""
        self._ota_pause.set()
        self.transport.stop()
        time.sleep(0.35)
        try:
            bin_path = MERGED_BIN_PATH
            if not bin_path.exists():
                info = self._release_info
                if not info.get("fw_merged_url"):
                    info = check_latest_release()
                    if info.get("ok"):
                        self._release_info = info
                url = str(info.get("fw_merged_url") or "")
                if not url:
                    return {
                        "ok": False,
                        "error": "No merged firmware found locally or on GitHub Releases yet.",
                    }
                tmp_bin = Path(tempfile.gettempdir()) / "SproutUpdater" / "sprout-firmware-merged.bin"
                bin_path = download_file(url, tmp_bin, timeout=60.0)

            res = flash_merged_firmware_usb(port.strip(), bin_path, no_reset=bool(no_reset))
            return res
        except Exception as exc:
            return {"ok": False, "error": str(exc)}
        finally:
            self.transport.clear_probed_ports()
            self._cached_usb_ports = list_serial_ports()
            self._last_usb_list_ts = time.monotonic()
            self.transport.start_mdns()
            self._ota_pause.clear()

    def ota_update_firmware(self) -> dict[str, Any]:
        """One-click wireless OTA firmware update (uses local build or latest GitHub Release)."""
        bin_path: Path | None = FIRMWARE_BIN_PATH if FIRMWARE_BIN_PATH.exists() else None
        if bin_path is None:
            info = self._release_info
            if not info.get("fw_ota_url"):
                info = check_latest_release()
                if info.get("ok"):
                    self._release_info = info
            url = str(info.get("fw_ota_url") or "")
            if url:
                try:
                    tmp_bin = Path(tempfile.gettempdir()) / "SproutUpdater" / "sprout-firmware.bin"
                    bin_path = download_file(url, tmp_bin, timeout=60.0)
                except Exception as exc:
                    return {"ok": False, "error": f"Could not download firmware from GitHub: {exc}"}
        if bin_path is None or not bin_path.exists():
            return {"ok": False, "error": "No firmware .bin found locally or in GitHub Releases."}

        host = (
            self.transport.last_status.get("ip")
            or self.transport.connection_info.get("wifi_host")
            or self._settings.get("manual_ip")
            or self._settings.get("last_wifi_ip")
            or "sprout.local"
        )
        self._ota_pause.set()
        time.sleep(0.4)
        try:
            with open(bin_path, "rb") as f:
                r = requests.post(
                    f"http://{host}/api/ota",
                    files={"firmware": ("firmware.bin", f, "application/octet-stream")},
                    headers={"Connection": "close"},
                    timeout=(5, 50),
                )
            if r.status_code != 200:
                return {"ok": False, "error": f"Cube returned HTTP {r.status_code}: {r.text}"}
            for _ in range(15):
                time.sleep(1.0)
                try:
                    chk = requests.get(
                        f"http://{host}/api/status",
                        headers={"Connection": "close"},
                        timeout=2.0,
                    )
                    if chk.status_code == 200:
                        break
                except Exception:
                    pass
            self.transport.poll_events_and_status()
            state = self.get_state()
            state["ok"] = True
            state["ota_message"] = f"Updated Sprout wirelessly at {host}!"
            return state
        except Exception as exc:
            return {"ok": False, "error": f"OTA failed ({host}): {exc}"}
        finally:
            self._ota_pause.clear()

    def lookup_and_set_location(self, query: str) -> dict[str, Any]:
        q = query.strip()
        if not q:
            return {"ok": False, "error": "Enter a city name or postal code."}
        try:
            r = requests.get(
                "https://geocoding-api.open-meteo.com/v1/search",
                params={"name": q, "count": 1, "language": "en", "format": "json"},
                timeout=6.0,
            )
            results = r.json().get("results") if r.status_code == 200 else None
            if not results:
                return {"ok": False, "error": f'Could not find "{q}". Try a nearby city name!'}
            hit = results[0]
            name_parts = [hit.get("name", q)]
            if hit.get("admin1"):
                name_parts.append(hit["admin1"])
            elif hit.get("country"):
                name_parts.append(hit["country"])
            city_label = ", ".join(name_parts)
            self._settings["city"] = city_label
            self._settings["lat"] = float(hit["latitude"])
            self._settings["lon"] = float(hit["longitude"])
            self._save_settings()

            self._fetch_and_push_weather()
            self._last_weather_push = time.monotonic()
            state = self.get_state()
            state["ok"] = True
            state["resolved_city"] = city_label
            return state
        except Exception as exc:
            return {"ok": False, "error": str(exc)}

    def refresh_weather(self) -> dict[str, Any]:
        self._fetch_and_push_weather()
        self._last_weather_push = time.monotonic()
        return self.get_state()

    def _is_startup_enabled(self) -> bool:
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, RUN_REG_PATH, 0, winreg.KEY_READ) as k:
                winreg.QueryValueEx(k, RUN_REG_NAME)
                return True
        except FileNotFoundError:
            return False
        except Exception:
            return False

    def set_start_with_windows(self, enabled: bool) -> dict[str, Any]:
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, RUN_REG_PATH, 0, winreg.KEY_SET_VALUE) as k:
                if enabled:
                    winreg.SetValueEx(k, RUN_REG_NAME, 0, winreg.REG_SZ, _get_startup_command())
                else:
                    try:
                        winreg.DeleteValue(k, RUN_REG_NAME)
                    except FileNotFoundError:
                        pass
        except Exception:
            pass
        self._cached_startup_enabled = self._is_startup_enabled()
        return self.get_state()
