"""Backend API bridge for the Sprout Windows Companion App."""
from __future__ import annotations

import datetime
import json
import logging
from logging.handlers import RotatingFileHandler
import os
import re
import shutil
import socket
import subprocess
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

from call_sync import get_call_status
from media_sync import get_now_playing
from system_sync import get_system_stats
from transport import SproutTransport
from updater import (
    APP_VERSION,
    GITHUB_REPO,
    apply_windows_exe_update,
    check_latest_release,
    download_file,
    flash_merged_firmware_usb,
    list_serial_ports,
    parse_version,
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
SENSORS_FIRMWARE_BIN_PATH = PROJECT_DIR / "firmware" / ".pio" / "build" / "nmtv154_sensors" / "firmware.bin"
SENSORS_MERGED_BIN_PATH = PROJECT_DIR / "dist" / "sprout-firmware-sensors-merged.bin"


def _normalize_fw_variant(variant: str | None) -> str:
    return "sensors" if str(variant or "").strip().lower() == "sensors" else "standard"


def _find_local_ota_bin(variant: str = "standard") -> Path | None:
    """Return the first available local/bundled OTA firmware.bin for the chosen variant."""
    is_sensors = (_normalize_fw_variant(variant) == "sensors")
    fname = "sprout-firmware-sensors.bin" if is_sensors else "sprout-firmware.bin"
    pio_bin = SENSORS_FIRMWARE_BIN_PATH if is_sensors else FIRMWARE_BIN_PATH
    candidates: list[Path] = [pio_bin]
    if hasattr(sys, "_MEIPASS"):
        candidates.append(Path(sys._MEIPASS) / fname)
    candidates.append(Path(sys.executable).resolve().parent / fname)
    candidates.append(PROJECT_DIR / "dist" / fname)
    for p in candidates:
        try:
            if p.is_file() and p.stat().st_size > 0:
                return p
        except OSError:
            pass
    return None


def _find_local_merged_bin(variant: str = "standard") -> Path | None:
    """Return the first available local/bundled merged 0x0 USB firmware.bin for the chosen variant."""
    is_sensors = (_normalize_fw_variant(variant) == "sensors")
    fname = "sprout-firmware-sensors-merged.bin" if is_sensors else "sprout-firmware-merged.bin"
    dist_bin = SENSORS_MERGED_BIN_PATH if is_sensors else MERGED_BIN_PATH
    candidates: list[Path] = [
        Path(sys.executable).resolve().parent / fname,
    ]
    if hasattr(sys, "_MEIPASS"):
        candidates.append(Path(sys._MEIPASS) / fname)
    candidates.append(dist_bin)
    candidates.append(Path.cwd() / fname)
    candidates.append(Path.cwd() / "dist" / fname)
    for p in candidates:
        try:
            if p.is_file() and p.stat().st_size > 0:
                return p
        except OSError:
            pass
    return None


RUN_REG_PATH = r"Software\Microsoft\Windows\CurrentVersion\Run"
RUN_REG_NAME = "SproutDeskBuddy"

DEFAULT_SETTINGS: dict[str, Any] = {
    "ui_theme": "dark",
    "minimize_to_tray": True,
    "win_notifications": True,
    "now_playing_enabled": True,
    "on_air_enabled": True,
    "game_quiet_enabled": True,
    "countdown_label": "",
    "countdown_date": "",
    "birthday_mmdd": "",
    "outfits": [],
    "manual_ip": "",
    "last_wifi_ip": "",
    "paired_device_id": "",
    "pair_token": "",
    "paired_device_name": "",
    "paired_hostname": "",
    "firmware_variant": "standard",  # "standard" | "sensors"
    "auto_update_enabled": True,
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
         .replace("\U0001f344", "*")
         .replace("\u2728", "*")
         .replace("\U0001f33f", "~")
         .replace("\U0001f331", "~")
         .replace("\U0001f4a7", "~")
         .replace("\U0001f375", "[tea]")
         .replace("\U0001f3b5", "~")
         .replace("\u266a", "~")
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


def _parse_netsh_wifi_output(raw: str) -> list[dict[str, Any]]:
    """Parse `netsh wlan show networks mode=bssid` output into deduplicated network records."""
    by_ssid: dict[str, dict[str, Any]] = {}
    cur_ssid = ""
    cur_secure = True
    cur_rssi: int | None = None
    cur_pct = 0
    cur_band_24 = False

    def _commit() -> None:
        if not cur_ssid or cur_rssi is None:
            return
        prev = by_ssid.get(cur_ssid)
        cand = {
            "ssid": cur_ssid,
            "rssi": cur_rssi,
            "signal_pct": cur_pct,
            "secure": cur_secure,
            "band_24": cur_band_24,
        }
        if prev is None:
            by_ssid[cur_ssid] = cand
        else:
            # Prefer 2.4 GHz entry if both 2.4 and 5 GHz exist; otherwise keep stronger signal
            if cand["band_24"] and not prev["band_24"]:
                by_ssid[cur_ssid] = cand
            elif cand["band_24"] == prev["band_24"] and cand["rssi"] > prev["rssi"]:
                by_ssid[cur_ssid] = cand

    for line in (raw or "").splitlines():
        m_ssid = re.match(r"^\s*SSID\s+\d+\s*:\s*(.*)$", line)
        if m_ssid:
            _commit()
            cur_ssid = m_ssid.group(1).strip()
            cur_secure = True
            cur_rssi = None
            cur_pct = 0
            cur_band_24 = False
            continue
        if not cur_ssid:
            continue
        m_auth = re.match(r"^\s*Authentication\s*:\s*(.+)$", line, re.IGNORECASE)
        if m_auth:
            cur_secure = (m_auth.group(1).strip().lower() != "open")
            continue
        m_bssid = re.match(r"^\s*BSSID\s+\d+\s*:", line, re.IGNORECASE)
        if m_bssid:
            _commit()
            cur_rssi = None
            cur_pct = 0
            cur_band_24 = False
            continue
        m_sig = re.match(r"^\s*Signal\s*:\s*(\d+)\s*%", line, re.IGNORECASE)
        if m_sig:
            pct = max(0, min(100, int(m_sig.group(1))))
            cur_pct = pct
            cur_rssi = -100 + (pct // 2)
            continue
        m_ch = re.match(r"^\s*Channel\s*:\s*(\d+)", line, re.IGNORECASE)
        if m_ch:
            ch = int(m_ch.group(1))
            cur_band_24 = (1 <= ch <= 14)
            continue
    _commit()

    results = list(by_ssid.values())
    results.sort(key=lambda x: (not x["band_24"], -int(x["rssi"]), x["ssid"].lower()))
    return results[:15]


def _scan_windows_wifi() -> list[dict[str, Any]]:
    try:
        proc = subprocess.run(
            ["netsh", "wlan", "show", "networks", "mode=bssid"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="ignore",
            timeout=6.0,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        if proc.returncode != 0:
            return []
        return _parse_netsh_wifi_output(proc.stdout)
    except Exception as exc:
        log.debug("Windows Wi-Fi scan failed: %s", exc)
        return []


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
        self.transport.set_pairing(
            self._settings.get("paired_device_id", ""),
            self._settings.get("pair_token", ""),
        )
        self.transport.set_on_wifi_ip(self._on_wifi_ip_learned)
        self.transport.set_on_auth_lost(self._on_auth_lost)
        self.transport.set_event_callback(self._on_device_event)

        self._stop_event = threading.Event()
        self._ota_pause = threading.Event()
        self._calibrating_imu_until: float = 0.0
        self._weather_busy = threading.Event()
        self._auto_update_busy = threading.Event()
        self._bg_thread: threading.Thread | None = None
        self._cached_usb_ports: list[dict[str, Any]] = list_serial_ports()
        self._cached_discovered_cubes: list[dict[str, Any]] = []
        self._last_usb_list_ts: float = time.monotonic()
        self._last_release_check: float = 0.0
        self._last_neighbor_refresh: float = 0.0
        self._neighbor_refresh_busy = threading.Event()
        self._auto_attempted_fw_ver: str = ""
        self._auto_attempted_app_ver: str = ""
        self._cached_startup_enabled: bool = self._is_startup_enabled()
        log.info("SproutApi initialized (v%s)", APP_VERSION)
        self._last_time_sync: float = 0.0
        self._last_weather_push: float = 0.0
        self._last_media_poll: float = 0.0
        self._last_call_poll: float = 0.0
        self._last_sys_poll: float = 0.0
        self._last_sys_push: float = 0.0
        self._last_nudge_ts: float = time.monotonic()
        self._nudge_toggle: bool = False
        self._cached_weather: dict[str, Any] | None = None
        self._forecast: list[dict[str, Any]] = []
        self._last_alert_notified: str = ""
        self._last_media_sent: tuple[bool, str, str] | None = None
        self._current_media: dict[str, Any] = {"playing": False, "title": "", "artist": ""}
        self._last_call_sent: tuple[bool, str] | None = None
        self._current_call: dict[str, Any] = {"active": False, "app": "", "mic": False, "cam": False}
        self._last_sys_sent: tuple[bool, str, int, int, int] | None = None
        self._current_sys_stats: dict[str, Any] = {"cpu": 0, "ram": 0, "gpu": -1, "fullscreen": False, "game_name": ""}
        self._last_countdown_date_checked: str = ""
        self._ui_visible: bool = True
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

    def set_ui_visible(self, visible: bool) -> None:
        self._ui_visible = bool(visible)

    def _is_game_quiet(self) -> bool:
        return bool(self._settings.get("game_quiet_enabled", True) and self._current_sys_stats.get("fullscreen"))

    def _notify_windows(self, title: str, message: str, urgent: bool = False) -> None:
        if not self._settings.get("win_notifications", True):
            return
        if not urgent and self._is_game_quiet():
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
        self._last_release_check = time.monotonic()
        if info.get("ok"):
            self._release_info = info
            if info.get("update_available"):
                if not self._settings.get("auto_update_enabled", True):
                    self._notify_windows(
                        f"Sprout v{info['latest_version']} Available!",
                        "Open Sprout and click Update & Restart to upgrade.",
                    )
            self._emit_snapshot()
            self._maybe_run_auto_update()

    def _pc_host_label(self) -> str:
        try:
            return _sanitize_ascii(socket.gethostname(), 24) or "Windows PC"
        except Exception:
            return "Windows PC"

    def _on_auth_lost(self) -> None:
        log.warning("Cube pairing auth lost; prompting re-pair")
        self._notify_windows(
            "Sprout Pairing Reset",
            "Your cube is no longer paired to this PC. Open Sprout to pair again.",
            urgent=True,
        )
        self._emit_snapshot(extra_event="auth_lost")

    def _is_safe_for_auto_update(self) -> bool:
        if self._ota_pause.is_set() or self._auto_update_busy.is_set():
            return False
        if self._is_game_quiet():
            return False
        if self._current_call.get("active"):
            return False
        st = self.transport.last_status
        if st.get("timer_running"):
            return False
        if st.get("visit_state") not in (None, "", "home"):
            return False
        if st.get("pairing_active"):
            return False
        return True

    def _maybe_run_auto_update(self) -> None:
        if not self._settings.get("auto_update_enabled", True):
            return
        if not self._is_safe_for_auto_update():
            return
        rel = self._release_info or {}
        if not rel.get("ok"):
            return

        def _worker() -> None:
            if self._auto_update_busy.is_set():
                return
            self._auto_update_busy.set()
            try:
                latest_ver = str(rel.get("latest_version") or "")
                fw_ota_url = str(rel.get("fw_ota_url") or "")
                target_candidates = [APP_VERSION]
                if fw_ota_url and latest_ver:
                    target_candidates.append(latest_ver)
                target_fw = max(target_candidates, key=parse_version)

                # 1. Auto-update paired cube firmware over Wi-Fi first (preserving its active Standard vs Sensors variant!)
                cube_fw = str(self.transport.last_status.get("fw") or "")
                cube_var = "sensors" if self.transport.last_status.get("sensors_build") else "standard"
                if (
                    self.transport.is_paired
                    and self.transport.connection_info["connected"]
                    and cube_fw
                    and parse_version(target_fw) > parse_version(cube_fw)
                    and target_fw != self._auto_attempted_fw_ver
                ):
                    self._auto_attempted_fw_ver = target_fw
                    log.info("Quiet auto-update: updating paired cube (%s) v%s -> v%s", cube_var, cube_fw, target_fw)
                    res = self.ota_update_firmware(variant=cube_var)
                    if res.get("ok"):
                        self._notify_windows(
                            f"Sprout Cube Updated to v{target_fw}!",
                            "Your desk buddy updated quietly over Wi-Fi.",
                        )
                        self._emit_snapshot()
                    else:
                        log.warning("Quiet cube auto-update failed: %s", res.get("error"))

                # 2. Auto-update Windows companion app using NSIS SproutSetup.exe if running packaged build
                update_url = str(rel.get("installer_url") or rel.get("exe_url") or "")
                if (
                    getattr(sys, "frozen", False)
                    and rel.get("update_available")
                    and update_url
                    and latest_ver
                    and latest_ver != self._auto_attempted_app_ver
                ):
                    self._auto_attempted_app_ver = latest_ver
                    log.info("Quiet auto-update: upgrading app via installer -> v%s", latest_ver)
                    res = apply_windows_exe_update(
                        update_url,
                        launch_minimized=(not self._ui_visible),
                    )
                    if res.get("ok") and res.get("restarting") and self._on_quit_app:
                        self._notify_windows(
                            f"Updating Sprout to v{latest_ver}",
                            "Installing update quietly and restarting...",
                        )
                        threading.Timer(0.4, self._on_quit_app).start()
                    else:
                        log.warning("Quiet app auto-update failed: %s", res.get("error"))
            finally:
                self._auto_update_busy.clear()

        threading.Thread(target=_worker, daemon=True).start()

    def stop(self) -> None:
        self._stop_event.set()
        try:
            if self.transport.connection_info.get("connected"):
                if self._last_call_sent and self._last_call_sent[0]:
                    self.transport.send_command({"cmd": "on_air", "active": False, "app": ""}, timeout=0.8)
                if self._last_sys_sent and self._last_sys_sent[0]:
                    self.transport.send_command({"cmd": "pc_stats", "game_quiet": False, "game_name": ""}, timeout=0.8)
                if self._last_media_sent and self._last_media_sent[0]:
                    self.transport.send_command({"cmd": "now_playing", "playing": False, "title": "", "artist": ""}, timeout=0.8)
        except Exception:
            pass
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
            if time.monotonic() < self._calibrating_imu_until:
                self._stop_event.wait(0.25)
                continue

            was_connected = self.transport.connection_info["connected"]
            status = self.transport.poll_events_and_status()
            is_connected = self.transport.connection_info["connected"]

            now = time.monotonic()

            # Check scheduled daily reminders even if cube reconnects moments later
            self._check_daily_reminders(is_connected)

            if is_connected:
                if not was_connected:
                    # Force re-sync of music, call status, PC stats, countdown & birthday after reconnect
                    self._last_media_sent = None
                    self._last_call_sent = None
                    self._last_sys_sent = None
                    self._last_countdown_date_checked = datetime.date.today().isoformat()
                    self._push_countdown_to_cube()
                    self._push_birthday_to_cube()
                else:
                    today_iso = datetime.date.today().isoformat()
                    if today_iso != self._last_countdown_date_checked:
                        self._last_countdown_date_checked = today_iso
                        self._push_countdown_to_cube()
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

                # Poll Windows "On Air" / Discord & Call status every ~3 seconds
                if now - self._last_call_poll >= 3.0:
                    self._last_call_poll = now
                    self._sync_on_air()

                # Poll local PC CPU/RAM/GPU & fullscreen game state every ~3 seconds
                if now - self._last_sys_poll >= 3.0:
                    self._last_sys_poll = now
                    self._sync_system_stats(now)

                # Check gentle hydration / stretch nudge scheduler
                self._maybe_send_scheduled_nudge(now)

            # Refresh Wi-Fi neighbor /api/info every 60s so custom nicknames stay live
            if now - self._last_neighbor_refresh >= 60.0 and self.transport.get_neighbors():
                if not self._neighbor_refresh_busy.is_set():
                    self._neighbor_refresh_busy.set()
                    self._last_neighbor_refresh = now

                    def _nb_worker() -> None:
                        try:
                            _, changed = self.transport.refresh_neighbors_info()
                            if changed:
                                self._emit_snapshot()
                        except Exception:
                            pass
                        finally:
                            self._neighbor_refresh_busy.clear()

                    threading.Thread(target=_nb_worker, daemon=True).start()

            # Periodic GitHub Releases check every 4 hours (14400s) for quiet auto-update
            if self._last_release_check > 0 and (now - self._last_release_check >= 14400.0):
                self._last_release_check = now
                info = check_latest_release()
                if info.get("ok"):
                    self._release_info = info
                    self._emit_snapshot()
                    self._maybe_run_auto_update()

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
            if self._last_media_sent is None or self._last_media_sent[0]:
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

    def _sync_on_air(self) -> None:
        if not self._settings.get("on_air_enabled", True):
            if self._last_call_sent is None or self._last_call_sent[0]:
                self._last_call_sent = (False, "")
                self._current_call = {"active": False, "app": "", "mic": False, "cam": False}
                self.transport.send_command({"cmd": "on_air", "active": False, "app": ""})
                log.info("On Air disabled; cleared cube status")
            return

        info = get_call_status()
        self._current_call = info
        active = bool(info.get("active"))
        app_ascii = _sanitize_ascii(str(info.get("app") or ""), 18) if active else ""
        sig = (active, app_ascii)
        if sig != self._last_call_sent:
            self._last_call_sent = sig
            self.transport.send_command({
                "cmd": "on_air",
                "active": active,
                "app": app_ascii,
            })
            log.info("On Air status changed: active=%s app=%s mic=%s cam=%s", active, app_ascii, info.get("mic"), info.get("cam"))

    def _sync_system_stats(self, now: float) -> None:
        in_potions = self.transport.last_status.get("mode") == "potions"
        stats = get_system_stats(include_perf=(self._ui_visible or in_potions))
        self._current_sys_stats = stats
        quiet = bool(self._settings.get("game_quiet_enabled", True) and stats.get("fullscreen"))
        game_name = _sanitize_ascii(str(stats.get("game_name") or ""), 22) if quiet else ""
        cpu = int(stats.get("cpu", 0))
        ram = int(stats.get("ram", 0))
        gpu = int(stats.get("gpu", -1))

        prev = self._last_sys_sent
        quiet_changed = (prev is None) or ((quiet, game_name) != (prev[0], prev[1]))
        first_potions = in_potions and (prev is None or prev[2] < 0)
        potions_delta = in_potions and (
            first_potions
            or (
                (now - self._last_sys_push >= 2.5)
                and (
                    prev is None
                    or abs(cpu - prev[2]) >= 2
                    or abs(ram - prev[3]) >= 2
                    or abs(gpu - prev[4]) >= 2
                )
            )
        )
        if quiet_changed or potions_delta:
            self._last_sys_sent = (quiet, game_name, cpu, ram, gpu)
            self._last_sys_push = now
            self.transport.send_command({
                "cmd": "pc_stats",
                "cpu": cpu,
                "ram": ram,
                "gpu": gpu,
                "game_quiet": quiet,
                "game_name": game_name,
            })

    def _compute_countdown_days(self) -> int:
        raw = str(self._settings.get("countdown_date") or "").strip()
        if not raw:
            return -1
        try:
            target = datetime.date.fromisoformat(raw)
            return max(-1, (target - datetime.date.today()).days)
        except Exception:
            return -1

    def _push_countdown_to_cube(self) -> None:
        label = _sanitize_ascii(str(self._settings.get("countdown_label") or ""), 18)
        days = self._compute_countdown_days() if label else -1
        self.transport.send_command({"cmd": "set_countdown", "label": label, "days": days})

    def _push_birthday_to_cube(self) -> None:
        raw = str(self._settings.get("birthday_mmdd") or "").strip()
        mo, dy = 0, 0
        if "-" in raw:
            parts = raw.split("-")
            if len(parts) == 2 and parts[0].isdigit() and parts[1].isdigit():
                m_v, d_v = int(parts[0]), int(parts[1])
                if 1 <= m_v <= 12 and 1 <= d_v <= 31:
                    mo, dy = m_v, d_v
        self.transport.send_command({"cmd": "set_birthday", "month": mo, "day": dy})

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
            self._notify_windows(f"NWS Weather Alert ({city or 'Local'})", alert_title or alert_kind.title(), urgent=True)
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
                if is_connected and not self._is_game_quiet():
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
        if st.get("sleeping") or self._is_game_quiet():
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
            paired_id = str(self._settings.get("paired_device_id") or "")
            paired_name = str(self._settings.get("paired_device_name") or "")
            paired_host = str(self._settings.get("paired_hostname") or "")
            auto_update_enabled = bool(self._settings.get("auto_update_enabled", True))
        # Do not expose raw secret token to the WebView DOM
        settings_copy.pop("pair_token", None)
        dev_st = self.transport.last_status
        if dev_st.get("name") and paired_id and str(dev_st.get("device_id") or "").lower() == paired_id.lower():
            paired_name = str(dev_st.get("name"))
        if dev_st.get("hostname") and paired_id and str(dev_st.get("device_id") or "").lower() == paired_id.lower():
            paired_host = str(dev_st.get("hostname"))

        selected_variant = _normalize_fw_variant(self._settings.get("firmware_variant"))
        latest_ver = str(self._release_info.get("latest_version") or "")
        url_key = "fw_sensors_ota_url" if selected_variant == "sensors" else "fw_ota_url"
        fw_ota_url = str(self._release_info.get(url_key) or "")
        target_candidates = [APP_VERSION]
        if fw_ota_url and latest_ver:
            target_candidates.append(latest_ver)
        target_fw_version = max(target_candidates, key=parse_version)
        cube_fw = str(dev_st.get("fw") or "")
        cube_variant = "sensors" if dev_st.get("sensors_build") else str(dev_st.get("fw_variant") or "standard")
        variant_mismatch = bool(
            self.transport.connection_info["connected"]
            and cube_fw
            and _normalize_fw_variant(cube_variant) != selected_variant
        )
        cube_update_available = bool(
            self.transport.connection_info["connected"]
            and cube_fw
            and (parse_version(target_fw_version) > parse_version(cube_fw) or variant_mismatch)
        )
        return {
            "app_version": APP_VERSION,
            "github_repo": GITHUB_REPO,
            "connection": self.transport.connection_info,
            "pairing": {
                "paired": self.transport.is_paired,
                "device_id": paired_id,
                "name": paired_name or "Sprout",
                "hostname": paired_host or (f"sprout-{paired_id}.local" if paired_id else ""),
                "auth_lost": self.transport.auth_lost,
            },
            "discovered_cubes": list(self._cached_discovered_cubes),
            "neighbors": self.transport.get_neighbors(),
            "device": dev_st,
            "settings": settings_copy,
            "forecast": list(self._forecast),
            "now_playing": dict(self._current_media),
            "on_air": dict(self._current_call),
            "system_stats": dict(self._current_sys_stats),
            "release": dict(self._release_info),
            "usb_ports": list(self._cached_usb_ports),
            "firmware_variant": selected_variant,
            "target_fw_version": target_fw_version,
            "cube_update_available": cube_update_available,
            "ota_bin_exists": bool(_find_local_ota_bin(selected_variant)) or bool(fw_ota_url),
            "auto_update_enabled": auto_update_enabled,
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

    def give_treat(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "give_treat"})
        return self.get_state()

    def set_mode(self, mode: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_mode", "mode": mode})
        if mode == "potions":
            self._last_sys_sent = None
            self._last_sys_push = 0.0
            self._sync_system_stats(time.monotonic())
        return self.get_state()

    def set_theme(self, theme: str) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_theme", "theme": theme})
        return self.get_state()

    def set_character(self, character: str) -> dict[str, Any]:
        clean = str(character or "sprout").strip().lower()
        if clean == "shepherd":
            clean = "dog"
        if clean not in ("sprout", "bunny", "raccoon", "dog", "kitty"):
            clean = "sprout"
        self.transport.send_command({"cmd": "set_character", "character": clean})
        return self.get_state()

    def sing_sprout(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "sing"})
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
        raw = str(text or "").strip()
        clean = _sanitize_ascii(raw, 110)
        if raw and not clean:
            clean = "*"
        self.transport.send_command({
            "cmd": "say",
            "text": clean,
            "seconds": int(seconds),
            "kind": kind,
        })
        return self.get_state()

    def clear_note(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "say", "text": "", "seconds": 0})
        return self.get_state()

    def add_reminder(self, time_str: str, text: str) -> dict[str, Any]:
        raw_t = str(time_str or "").strip()
        clean_txt = str(text or "").strip()[:90]
        parts = raw_t.split(":")
        if len(parts) != 2 or not (parts[0].isdigit() and parts[1].isdigit()):
            return self.get_state()
        hh, mm = int(parts[0]), int(parts[1])
        if not (0 <= hh <= 23 and 0 <= mm <= 59) or not clean_txt:
            return self.get_state()
        clean_t = f"{hh:02d}:{mm:02d}"
        with self._settings_lock:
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
        with self._settings_lock:
            for rem in self._settings.get("reminders", []):
                if rem.get("id") == rid:
                    rem["enabled"] = bool(enabled)
            self._save_settings()
        return self.get_state()

    def delete_reminder(self, rid: str) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["reminders"] = [r for r in self._settings.get("reminders", []) if r.get("id") != rid]
            self._save_settings()
        return self.get_state()

    def save_nudge_settings(self, enabled: bool, interval_min: int, kind: str) -> dict[str, Any]:
        with self._settings_lock:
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
        with self._settings_lock:
            self._settings["ui_theme"] = "light" if theme == "light" else "dark"
            self._save_settings()
        return self.get_state()

    def set_minimize_to_tray(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["minimize_to_tray"] = bool(enabled)
            self._save_settings()
        return self.get_state()

    def set_windows_notifications(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["win_notifications"] = bool(enabled)
            self._save_settings()
        return self.get_state()

    def set_now_playing_enabled(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["now_playing_enabled"] = bool(enabled)
            self._save_settings()
        self._sync_now_playing()
        return self.get_state()

    def set_on_air_enabled(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["on_air_enabled"] = bool(enabled)
            self._save_settings()
        self._sync_on_air()
        return self.get_state()

    def set_game_quiet_enabled(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["game_quiet_enabled"] = bool(enabled)
            self._save_settings()
        self._sync_system_stats(time.monotonic())
        return self.get_state()

    def set_pet_name(self, name: str) -> dict[str, Any]:
        clean = _sanitize_ascii(name, 18) or "Sprout"
        self.transport.send_command({"cmd": "set_name", "name": clean})
        with self._settings_lock:
            paired_id = str(self._settings.get("paired_device_id") or "").strip().lower()
            if paired_id:
                self._settings["paired_device_name"] = clean
                self._save_settings()
        if paired_id:
            self.transport.update_discovered_name(paired_id, clean)
        return self.get_state()

    def set_birthday(self, month: int, day: int) -> dict[str, Any]:
        try:
            m, d = int(month or 0), int(day or 0)
        except (TypeError, ValueError):
            state = self.get_state()
            state["birthday_saved"] = False
            state["birthday_error"] = "Please enter a valid day for that month."
            return state

        if m == 0:
            with self._settings_lock:
                self._settings["birthday_mmdd"] = ""
                self._save_settings()
            self._push_birthday_to_cube()
            state = self.get_state()
            state["birthday_saved"] = True
            state["birthday_cleared"] = True
            return state

        valid = False
        if 1 <= m <= 12 and 1 <= d <= 31:
            try:
                # Use leap year 2024 so Feb 29 is allowed while invalid dates like Feb 31 are rejected
                datetime.date(2024, m, d)
                valid = True
            except ValueError:
                valid = False

        if not valid:
            state = self.get_state()
            state["birthday_saved"] = False
            state["birthday_error"] = "Please enter a valid day for that month."
            return state

        mmdd = f"{m:02d}-{d:02d}"
        with self._settings_lock:
            self._settings["birthday_mmdd"] = mmdd
            self._save_settings()
        self._push_birthday_to_cube()
        state = self.get_state()
        state["birthday_saved"] = True
        return state

    def set_countdown(self, label: str, date_str: str) -> dict[str, Any]:
        clean_lbl = _sanitize_ascii(label, 18)
        clean_date = str(date_str or "").strip()
        if clean_date:
            try:
                datetime.date.fromisoformat(clean_date)
            except ValueError:
                clean_date = ""
        if not clean_lbl or not clean_date:
            clean_lbl = ""
            clean_date = ""
        with self._settings_lock:
            self._settings["countdown_label"] = clean_lbl
            self._settings["countdown_date"] = clean_date
            self._save_settings()
        self._push_countdown_to_cube()
        return self.get_state()

    def set_gestures(self, double_tap: int, long_press: int) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_gestures",
            "double_tap": max(0, min(4, int(double_tap))),
            "long_press": max(0, min(2, int(long_press))),
        })
        return self.get_state()

    # --- Optional Maker Hardware Mods: Firmware Option, Beeper & MPU-6050 IMU ---

    def set_firmware_variant(self, variant: str) -> dict[str, Any]:
        clean = _normalize_fw_variant(variant)
        with self._settings_lock:
            self._settings["firmware_variant"] = clean
            self._save_settings()
        return self.get_state()

    def set_buzzer_settings(
        self,
        mode: str,
        style: str,
        quiet: bool,
        muted: bool | None = None,
        hourly: bool | None = None,
    ) -> dict[str, Any]:
        m = str(mode or "tone").strip().lower()
        m = "off" if m == "off" else "tone"
        s = str(style or "cozy").strip().lower()
        if s in ("whisper", "soft"):
            s = "gentle"
        elif s in ("bright", "lively"):
            s = "cheerful"
        if s not in ("gentle", "cozy", "cheerful"):
            s = "cozy"
        payload: dict[str, Any] = {
            "cmd": "set_buzzer",
            "mode": m,
            "style": s,
            "quiet": bool(quiet),
        }
        if muted is not None:
            payload["muted"] = bool(muted)
        if hourly is not None:
            payload["hourly"] = bool(hourly)
        self.transport.send_command(payload)
        return self.get_state()

    def set_buzzer_muted(self, muted: bool) -> dict[str, Any]:
        self.transport.send_command({"cmd": "set_buzzer_muted", "muted": bool(muted)})
        return self.get_state()

    def test_buzzer(self, sound: str = "pat") -> dict[str, Any]:
        clean = str(sound or "pat").strip().lower()
        valid = ("pat", "treat", "timer", "dizzy", "visit", "alert", "boot", "knock", "tumble", "toy", "giggle", "sing", "hourly", "sleep", "wake")
        if clean not in valid:
            clean = "pat"
        self.transport.send_command({"cmd": "test_buzzer", "sound": clean})
        return self.get_state()

    def set_imu_settings(
        self,
        enabled: bool,
        shake_react: bool,
        flip_sleep: bool,
        auto_rotate: bool,
        invert_tilt: bool,
        roll_toy: bool = True,
        knock_react: bool = True,
    ) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_imu",
            "enabled": bool(enabled),
            "shake_react": bool(shake_react),
            "flip_sleep": bool(flip_sleep),
            "auto_rotate": bool(auto_rotate),
            "invert_tilt": bool(invert_tilt),
            "roll_toy": bool(roll_toy),
            "knock_react": bool(knock_react),
        })
        return self.get_state()

    def calibrate_imu(self) -> dict[str, Any]:
        res = self.transport.send_command({"cmd": "imu_calibrate"}, timeout=4.0)
        if res and res.get("ok"):
            self.transport.send_command({"cmd": "get_status"})
        state = self.get_state()
        state["imu_cal_result"] = res or {"ok": False, "error": "No response from cube"}
        return state

    def start_imu_calibration(self) -> dict[str, Any]:
        self._calibrating_imu_until = time.monotonic() + 10.0
        res = self.transport.send_command({"cmd": "imu_cal_start"}, timeout=3.0)
        if not res or not res.get("ok"):
            self._calibrating_imu_until = 0.0
            return res or {"ok": False, "error": "No response from cube"}
        return res

    def poll_imu_calibration(self) -> dict[str, Any]:
        self._calibrating_imu_until = time.monotonic() + 8.0
        res = self.transport.send_command({"cmd": "imu_cal_poll"}, timeout=1.5)
        return res or {"ok": False, "error": "No response from cube"}

    def cancel_imu_calibration(self) -> dict[str, Any]:
        self._calibrating_imu_until = 0.0
        self.transport.send_command({"cmd": "imu_cal_cancel"}, timeout=2.0)
        self.transport.send_command({"cmd": "get_status"}, timeout=2.0)
        return self.get_state()

    # --- Multi-Cube Discovery & 6-Digit PIN Pairing ---

    def refresh_neighbors(self) -> dict[str, Any]:
        self.transport.refresh_neighbors_info()
        self._last_neighbor_refresh = time.monotonic()
        return self.get_state()

    def scan_cubes(self) -> dict[str, Any]:
        self._cached_usb_ports = list_serial_ports()
        self._last_usb_list_ts = time.monotonic()
        self._cached_discovered_cubes = self.transport.scan_devices(include_usb=True)
        return self.get_state()

    def start_pairing(self, device_id: str, ip: str, usb_port: str) -> dict[str, Any]:
        res = self.transport.pair_start((ip or "").strip(), (usb_port or "").strip(), self._pc_host_label())
        log.info("start_pairing target=%s ip=%s usb=%s ok=%s", device_id, ip, usb_port, res.get("ok"))
        state = self.get_state()
        state["pair_result"] = res
        return state

    def confirm_pairing(self, device_id: str, ip: str, usb_port: str, pin: str) -> dict[str, Any]:
        clean_pin = "".join(ch for ch in str(pin or "") if ch.isdigit())
        if len(clean_pin) != 6:
            state = self.get_state()
            state["pair_result"] = {"ok": False, "error": "Enter the 6-digit PIN shown on the cube."}
            return state
        res = self.transport.pair_confirm(
            (ip or "").strip(),
            (usb_port or "").strip(),
            clean_pin,
            self._pc_host_label(),
        )
        log.info(
            "confirm_pairing target=%s ip=%s usb=%s ok=%s code=%s has_token=%s",
            device_id, ip, usb_port, res.get("ok"), res.get("code"), bool(res.get("token")),
        )
        if res.get("ok") and res.get("token") and res.get("device_id"):
            did = str(res["device_id"]).strip().lower()
            tok = str(res["token"]).strip()
            nm = str(res.get("name") or "Sprout")
            hn = str(res.get("hostname") or f"sprout-{did}.local")
            rip = str(res.get("ip") or ip or "").strip()
            with self._settings_lock:
                self._settings["paired_device_id"] = did
                self._settings["pair_token"] = tok
                self._settings["paired_device_name"] = nm
                self._settings["paired_hostname"] = hn
                if rip:
                    self._settings["last_wifi_ip"] = rip
                self._save_settings()
            self.transport.set_last_wifi_ip(rip)
            self.transport.set_pairing(did, tok)
            self.transport.mark_discovered_paired(did, True)
            if usb_port:
                time.sleep(0.15)
            self.transport.ensure_connected()
            if self.transport.connection_info["connected"]:
                self._sync_time_to_cube()
                self._push_countdown_to_cube()
                self._push_birthday_to_cube()
                self.transport.send_command({"cmd": "get_status"})
            self._cached_discovered_cubes = self.transport.scan_devices(include_usb=True)
        state = self.get_state()
        state["pair_result"] = res
        return state

    def cancel_pairing(self, device_id: str, ip: str, usb_port: str) -> dict[str, Any]:
        self.transport.pair_cancel((ip or "").strip(), (usb_port or "").strip())
        return self.get_state()

    def unpair_cube(self) -> dict[str, Any]:
        old_id = str(self._settings.get("paired_device_id") or "").strip().lower()
        if self.transport.connection_info["connected"]:
            try:
                self.transport.send_command({"cmd": "unpair"}, timeout=2.5)
            except Exception:
                pass
        with self._settings_lock:
            self._settings["paired_device_id"] = ""
            self._settings["pair_token"] = ""
            self._settings["paired_device_name"] = ""
            self._settings["paired_hostname"] = ""
            self._settings["last_wifi_ip"] = ""
            self._save_settings()
        log.info("unpair_cube completed (old_id=%s)", old_id)
        self.transport.mark_discovered_paired(old_id, False)
        self.transport.set_last_wifi_ip("")
        self.transport.set_pairing("", "")
        self._cached_discovered_cubes = self.transport.scan_devices(include_usb=True)
        return self.get_state()

    def usb_reset_pairing(self, usb_port: str) -> dict[str, Any]:
        res = self.transport.usb_reset_pairing((usb_port or "").strip())
        log.info("usb_reset_pairing port=%s ok=%s", usb_port, res.get("ok"))
        if res.get("ok"):
            did = str(res.get("device_id") or "").lower()
            self.transport.mark_discovered_paired(did, False)
            if did and did == str(self._settings.get("paired_device_id") or "").lower():
                with self._settings_lock:
                    self._settings["paired_device_id"] = ""
                    self._settings["pair_token"] = ""
                    self._settings["paired_device_name"] = ""
                    self._settings["paired_hostname"] = ""
                    self._save_settings()
                self.transport.set_pairing("", "")
        self._cached_discovered_cubes = self.transport.scan_devices(include_usb=True)
        state = self.get_state()
        state["usb_reset_result"] = res
        return state

    # --- Cube-to-Cube Visits & Socials ---

    def set_visits_settings(self, enabled: bool, auto_visits: bool) -> dict[str, Any]:
        self.transport.send_command({
            "cmd": "set_visits",
            "visits_enabled": bool(enabled),
            "auto_visits": bool(auto_visits),
        })
        return self.get_state()

    def send_visit(self, target_id: str, target_ip: str, target_name: str, duration_sec: int = 180) -> dict[str, Any]:
        res = self.transport.send_command({
            "cmd": "visit_send",
            "target_id": str(target_id or ""),
            "target_ip": str(target_ip or ""),
            "target_name": _sanitize_ascii(str(target_name or "Friend"), 18) or "Friend",
            "duration_sec": max(30, min(600, int(duration_sec))),
        }, timeout=5.0)
        state = self.get_state()
        state["visit_result"] = res or {"ok": False, "error": "Could not send visit"}
        return state

    def recall_visit(self) -> dict[str, Any]:
        self.transport.send_command({"cmd": "visit_recall"}, timeout=4.0)
        return self.get_state()

    def send_buddy_social(self, target_ip: str, kind: str, text: str = "") -> dict[str, Any]:
        clean_kind = str(kind or "wave").strip().lower()
        if clean_kind not in ("treat", "wave", "hug", "sparkles", "boop"):
            clean_kind = "wave"
        res = self.transport.send_command({
            "cmd": "visit_social",
            "target_ip": str(target_ip or ""),
            "kind": clean_kind,
            "text": _sanitize_ascii(str(text or ""), 44),
        }, timeout=5.0)
        state = self.get_state()
        state["social_result"] = res or {"ok": False, "error": "Could not reach buddy"}
        return state

    def set_auto_update_enabled(self, enabled: bool) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["auto_update_enabled"] = bool(enabled)
            self._save_settings()
        return self.get_state()

    def save_outfit(self, name: str) -> dict[str, Any]:
        clean = _sanitize_ascii(name, 20)
        if not clean:
            return self.get_state()
        st = self.transport.last_status
        acc = str(st.get("accessory") or "seasonal")
        if acc == "crown" and int(st.get("pats") or 0) < 100:
            acc = "seasonal"
        outfit = {
            "id": uuid.uuid4().hex[:8],
            "name": clean,
            "character": str(st.get("character") or "sprout"),
            "theme": str(st.get("theme") or "classic"),
            "accessory": acc,
            "mode": str(st.get("mode") or "pet"),
        }
        with self._settings_lock:
            outfits = self._settings.setdefault("outfits", [])
            outfits.append(outfit)
            self._settings["outfits"] = outfits[-8:]
            self._save_settings()
        return self.get_state()

    def apply_outfit(self, oid: str) -> dict[str, Any]:
        target = None
        with self._settings_lock:
            for o in self._settings.get("outfits", []):
                if o.get("id") == oid:
                    target = dict(o)
                    break
        if target:
            mode = str(target.get("mode") or "pet")
            payload: dict[str, Any] = {
                "cmd": "apply_outfit",
                "theme": target.get("theme", "classic"),
                "accessory": target.get("accessory", "seasonal"),
                "mode": mode,
            }
            if target.get("character"):
                payload["character"] = str(target["character"])
            self.transport.send_command(payload)
            if mode == "potions":
                self._last_sys_sent = None
                self._last_sys_push = 0.0
                self._sync_system_stats(time.monotonic())
        return self.get_state()

    def delete_outfit(self, oid: str) -> dict[str, Any]:
        with self._settings_lock:
            self._settings["outfits"] = [o for o in self._settings.get("outfits", []) if o.get("id") != oid]
            self._save_settings()
        return self.get_state()

    def set_manual_ip(self, ip: str) -> dict[str, Any]:
        clean = ip.strip()
        with self._settings_lock:
            self._settings["manual_ip"] = clean
            self._save_settings()
        self.transport.set_manual_ip(clean)
        self.transport.ensure_connected()
        return self.get_state()

    def scan_wifi(self) -> dict[str, Any]:
        """Scan nearby 2.4 GHz Wi-Fi networks using the cube first, falling back to Windows netsh."""
        if self.transport.connection_info["connected"]:
            resp = self.transport.send_command({"cmd": "wifi_scan"}, timeout=9.0)
            if resp and resp.get("event") == "wifi_scan" and isinstance(resp.get("networks"), list):
                nets = resp["networks"]
                if nets:
                    return {"ok": True, "source": "cube", "networks": nets}
        nets = _scan_windows_wifi()
        if nets:
            return {"ok": True, "source": "windows", "networks": nets}
        return {"ok": False, "error": "No Wi-Fi networks found (connect cube or enable Wi-Fi on PC)."}

    def set_wifi_tx_power(self, preset: str) -> dict[str, Any]:
        clean = str(preset or "max").strip().lower()
        if clean not in ("max", "balanced", "low_noise"):
            clean = "max"
        self.transport.send_command({"cmd": "set_wifi_tx_power", "tx_power": clean})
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
        if not info.get("installer_url"):
            info = check_latest_release()
            if info.get("ok"):
                self._release_info = info
        if not getattr(sys, "frozen", False):
            url = info.get("release_url") or f"https://github.com/{GITHUB_REPO}/releases"
            webbrowser.open(url)
            return {"ok": True, "message": "Opened GitHub Releases in your browser!"}
        update_url = str(info.get("installer_url") or info.get("exe_url") or "")
        log.info("Manual app update requested: url=%s", update_url)
        res = apply_windows_exe_update(update_url, launch_minimized=False)
        if res.get("ok") and res.get("restarting") and self._on_quit_app:
            threading.Timer(0.4, self._on_quit_app).start()
        return res

    def refresh_usb_ports(self) -> dict[str, Any]:
        self._cached_usb_ports = list_serial_ports()
        self._last_usb_list_ts = time.monotonic()
        return self.get_state()

    def flash_cube_first_time(self, port: str, no_reset: bool = True, variant: str = "") -> dict[str, Any]:
        """Built-in first-time USB flasher: uses local/bundled merged firmware or GitHub Release."""
        chosen_var = _normalize_fw_variant(variant or self._settings.get("firmware_variant"))
        is_sensors = (chosen_var == "sensors")
        url_key = "fw_sensors_merged_url" if is_sensors else "fw_merged_url"
        dl_name = "sprout-firmware-sensors-merged.bin" if is_sensors else "sprout-firmware-merged.bin"
        self._ota_pause.set()
        self.transport.stop()
        time.sleep(0.35)
        try:
            bin_path = _find_local_merged_bin(chosen_var)
            if bin_path is None:
                info = self._release_info
                if not info.get(url_key):
                    info = check_latest_release()
                    if info.get("ok"):
                        self._release_info = info
                url = str(info.get(url_key) or "")
                if not url:
                    return {
                        "ok": False,
                        "error": f"No {chosen_var} merged firmware found locally or on GitHub Releases yet.",
                    }
                tmp_bin = Path(tempfile.gettempdir()) / "SproutUpdater" / dl_name
                bin_path = download_file(url, tmp_bin, timeout=60.0)

            log.info("Flashing %s merged firmware %s onto %s (no_reset=%s)", chosen_var, bin_path, port.strip(), no_reset)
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

    def _resolve_ota_bin(self, variant: str = "standard") -> tuple[Path | None, str, str, str | None]:
        chosen_var = _normalize_fw_variant(variant)
        is_sensors = (chosen_var == "sensors")
        url_key = "fw_sensors_ota_url" if is_sensors else "fw_ota_url"
        dl_name = "sprout-firmware-sensors.bin" if is_sensors else "sprout-firmware.bin"
        info = self._release_info
        latest_ver = str(info.get("latest_version") or "")
        fw_ota_url = str(info.get(url_key) or "")
        local_bin = _find_local_ota_bin(chosen_var)
        bin_path: Path | None = None
        source_desc = ""
        target_ver = APP_VERSION

        if fw_ota_url and parse_version(latest_ver) > parse_version(APP_VERSION):
            try:
                tmp_bin = Path(tempfile.gettempdir()) / "SproutUpdater" / dl_name
                bin_path = download_file(fw_ota_url, tmp_bin, timeout=60.0)
                source_desc = fw_ota_url
                target_ver = latest_ver
            except Exception as exc:
                return (None, "", target_ver, f"Could not download firmware from GitHub: {exc}")
        elif local_bin is not None:
            bin_path = local_bin
            source_desc = str(local_bin)
            target_ver = APP_VERSION
        else:
            if not fw_ota_url:
                info = check_latest_release()
                if info.get("ok"):
                    self._release_info = info
                fw_ota_url = str(info.get(url_key) or "")
                latest_ver = str(info.get("latest_version") or APP_VERSION)
            if fw_ota_url:
                try:
                    tmp_bin = Path(tempfile.gettempdir()) / "SproutUpdater" / dl_name
                    bin_path = download_file(fw_ota_url, tmp_bin, timeout=60.0)
                    source_desc = fw_ota_url
                    target_ver = latest_ver
                except Exception as exc:
                    return (None, "", target_ver, f"Could not download firmware from GitHub: {exc}")
        if bin_path is None or not bin_path.exists():
            return (None, "", target_ver, f"No {chosen_var} firmware .bin found locally or in GitHub Releases.")
        return (bin_path, source_desc, target_ver, None)

    def ota_update_legacy(self, host: str) -> dict[str, Any]:
        """Upgrade an unpaired legacy v1.1.2 cube (no token endpoint yet) to v1.2.0+."""
        clean_host = (host or "").strip()
        if not clean_host:
            return {"ok": False, "error": "Missing legacy cube IP address."}
        bin_path, source_desc, target_ver, err = self._resolve_ota_bin()
        if err or bin_path is None:
            return {"ok": False, "error": err or "Firmware .bin unavailable."}
        log.info("Starting legacy OTA: target=v%s host=%s source=%s", target_ver, clean_host, source_desc)
        try:
            with open(bin_path, "rb") as f:
                r = requests.post(
                    f"http://{clean_host}/api/ota",
                    files={"firmware": ("firmware.bin", f, "application/octet-stream")},
                    headers={"Connection": "close"},
                    timeout=(5, 50),
                )
            if r.status_code != 200:
                return {"ok": False, "error": f"Legacy cube returned HTTP {r.status_code}: {r.text}"}
            for _ in range(18):
                time.sleep(1.0)
                try:
                    chk = requests.get(
                        f"http://{clean_host}/api/info",
                        headers={"Connection": "close"},
                        timeout=2.0,
                    )
                    if chk.status_code == 200:
                        break
                except Exception:
                    pass
            self._cached_discovered_cubes = self.transport.scan_devices(include_usb=True)
            state = self.get_state()
            state["ok"] = True
            state["ota_message"] = f"Upgraded legacy cube to v{target_ver}! Click Pair to link it."
            return state
        except Exception as exc:
            return {"ok": False, "error": f"Legacy OTA failed ({clean_host}): {exc}"}

    def ota_update_firmware(self, variant: str = "") -> dict[str, Any]:
        """One-click wireless OTA firmware update to the paired cube."""
        if not self.transport.is_paired:
            return {"ok": False, "error": "Pair a cube first (or click Update on a legacy cube in discovery)."}
        chosen_var = _normalize_fw_variant(variant or self._settings.get("firmware_variant"))
        bin_path, source_desc, target_ver, err = self._resolve_ota_bin(chosen_var)
        if err or bin_path is None:
            return {"ok": False, "error": err or "No firmware .bin found locally or in GitHub Releases."}

        paired_id = str(self._settings.get("paired_device_id") or "").lower()
        pair_token = str(self._settings.get("pair_token") or "")
        host = (
            self.transport.last_status.get("ip")
            or self.transport.connection_info.get("wifi_host")
            or self.transport.connection_info.get("mdns_ip")
            or self._settings.get("manual_ip")
            or self._settings.get("last_wifi_ip")
            or (f"sprout-{paired_id}.local" if paired_id else "")
        )
        if not host:
            return {"ok": False, "error": "Could not determine paired cube IP address."}

        headers = {"Connection": "close"}
        if pair_token:
            headers["X-Sprout-Token"] = pair_token

        log.info("Starting wireless OTA: target=v%s host=%s source=%s", target_ver, host, source_desc)
        self._ota_pause.set()
        time.sleep(0.4)
        try:
            upload_ok = False
            for attempt in range(1, 3):
                try:
                    with open(bin_path, "rb") as f:
                        r = requests.post(
                            f"http://{host}/api/ota",
                            files={"firmware": ("firmware.bin", f, "application/octet-stream")},
                            headers=headers,
                            timeout=(5, 50),
                        )
                    if r.status_code != 200:
                        log.warning("OTA HTTP error (%s): %s %s", host, r.status_code, r.text)
                        return {"ok": False, "error": f"Cube returned HTTP {r.status_code}: {r.text}"}
                    upload_ok = True
                    break
                except (requests.exceptions.ConnectionError, requests.exceptions.Timeout) as exc:
                    log.warning("OTA upload attempt %d/2 interrupted (%s): %s", attempt, host, exc)
                    time.sleep(3.0)
                    already_updated = False
                    for _ in range(6):
                        try:
                            chk = requests.get(
                                f"http://{host}/api/info",
                                headers={"Connection": "close"},
                                timeout=2.0,
                            )
                            if chk.status_code == 200:
                                cjson = chk.json()
                                cvar = "sensors" if cjson.get("sensors_build") else str(cjson.get("fw_variant") or "standard")
                                if str(cjson.get("fw") or "") == str(target_ver) and cvar == chosen_var:
                                    already_updated = True
                                    break
                        except Exception:
                            pass
                        time.sleep(1.5)
                    if already_updated:
                        log.info("Cube already rebooted onto target v%s after dropped reply", target_ver)
                        upload_ok = True
                        break
                    if attempt == 2:
                        raise
                    time.sleep(1.0)
            if upload_ok:
                for _ in range(15):
                    time.sleep(1.0)
                    try:
                        chk = requests.get(
                            f"http://{host}/api/info",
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
            v_lbl = "Sensors Mod" if chosen_var == "sensors" else "Standard"
            state["ota_message"] = f"Updated Sprout wirelessly to v{target_ver} ({v_lbl}) at {host}!"
            log.info("Wireless OTA complete: target=v%s (%s) host=%s", target_ver, chosen_var, host)
            return state
        except Exception as exc:
            log.warning("OTA failed (%s): %s", host, exc)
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
            with self._settings_lock:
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
