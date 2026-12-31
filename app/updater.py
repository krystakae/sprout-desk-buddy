"""GitHub Releases auto-updater & built-in first-time USB ESP32 flasher for Sprout."""
from __future__ import annotations

import io
import logging
import os
import subprocess
import sys
import tempfile
import time
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from typing import Any

import requests
import serial.tools.list_ports

log = logging.getLogger("sprout.updater")

APP_VERSION = "1.4.1"
GITHUB_REPO = "krystakae/sprout-desk-buddy"
RELEASES_API = f"https://api.github.com/repos/{GITHUB_REPO}/releases/latest"


def parse_version(v: str) -> tuple[int, ...]:
    clean = v.strip().lstrip("vV")
    parts: list[int] = []
    for p in clean.split("."):
        num = "".join(ch for ch in p if ch.isdigit())
        parts.append(int(num) if num else 0)
    return tuple(parts) or (0,)


_parse_version = parse_version


def check_latest_release() -> dict[str, Any]:
    """Query public GitHub Releases API (no auth/key required) for newer Sprout versions."""
    try:
        r = requests.get(
            RELEASES_API,
            headers={
                "Accept": "application/vnd.github+json",
                "User-Agent": f"SproutDeskBuddy/{APP_VERSION}",
            },
            timeout=6.0,
        )
        if r.status_code == 404:
            return {
                "ok": True,
                "current_version": APP_VERSION,
                "latest_version": APP_VERSION,
                "update_available": False,
                "message": "No releases published yet.",
            }
        if r.status_code != 200:
            return {"ok": False, "error": f"GitHub API returned HTTP {r.status_code}"}

        data = r.json()
        tag = str(data.get("tag_name") or APP_VERSION)
        latest_ver = tag.lstrip("vV")
        assets = data.get("assets") or []

        installer_url = ""
        installer_size = 0
        standalone_exe_url = ""
        fw_ota_url = ""
        fw_merged_url = ""
        fw_sensors_ota_url = ""
        fw_sensors_merged_url = ""
        for a in assets:
            name = str(a.get("name") or "").lower()
            url = str(a.get("browser_download_url") or "")
            size = int(a.get("size") or 0)
            if name.endswith(".exe"):
                if "setup" in name or "installer" in name:
                    installer_url = url
                    installer_size = size
                elif not standalone_exe_url:
                    standalone_exe_url = url
            elif name.endswith(".bin"):
                is_sensors = "sensor" in name
                is_merged = "merged" in name
                if is_sensors and is_merged:
                    fw_sensors_merged_url = url
                elif is_sensors:
                    fw_sensors_ota_url = url
                elif is_merged:
                    fw_merged_url = url
                else:
                    fw_ota_url = url

        exe_url = installer_url or standalone_exe_url
        update_avail = parse_version(latest_ver) > parse_version(APP_VERSION)
        return {
            "ok": True,
            "current_version": APP_VERSION,
            "latest_version": latest_ver,
            "tag": tag,
            "update_available": update_avail,
            "release_url": str(data.get("html_url") or f"https://github.com/{GITHUB_REPO}/releases"),
            "notes": str(data.get("body") or "")[:300],
            "installer_url": installer_url,
            "installer_size": installer_size,
            "exe_url": exe_url,
            "fw_ota_url": fw_ota_url,
            "fw_merged_url": fw_merged_url,
            "fw_sensors_ota_url": fw_sensors_ota_url,
            "fw_sensors_merged_url": fw_sensors_merged_url,
            "is_installed_exe": bool(getattr(sys, "frozen", False)),
        }
    except Exception as exc:
        return {"ok": False, "current_version": APP_VERSION, "error": str(exc)}


def download_file(url: str, dest: Path, timeout: float = 60.0) -> Path:
    r = requests.get(
        url,
        headers={"User-Agent": f"SproutDeskBuddy/{APP_VERSION}"},
        stream=True,
        timeout=timeout,
    )
    r.raise_for_status()
    dest.parent.mkdir(parents=True, exist_ok=True)
    part_path = dest.with_name(f"{dest.name}.{os.getpid()}.{int(time.time() * 1000)}.part")
    raw_len = r.headers.get("Content-Length")
    expected_len = int(raw_len) if (raw_len and raw_len.isdigit() and int(raw_len) > 0) else None
    written = 0
    try:
        with open(part_path, "wb") as f:
            for chunk in r.iter_content(chunk_size=65536):
                if chunk:
                    f.write(chunk)
                    written += len(chunk)
        if written <= 0:
            raise IOError("Downloaded file is empty.")
        if expected_len is not None and written != expected_len:
            raise IOError(f"Download truncated ({written}/{expected_len} bytes).")

        last_exc: Exception | None = None
        for attempt in range(6):
            try:
                os.replace(part_path, dest)
                return dest
            except (PermissionError, OSError) as exc:
                last_exc = exc
                time.sleep(0.15 * (attempt + 1))

        # Fallback if dest is locked by AV or another process handle (e.g. WinError 5/32)
        alt_dest = dest.with_name(f"{dest.stem}_{os.getpid()}_{int(time.time())}{dest.suffix}")
        try:
            os.replace(part_path, alt_dest)
            return alt_dest
        except Exception:
            if last_exc is not None:
                raise last_exc
            raise
    except Exception:
        try:
            if part_path.exists():
                part_path.unlink()
        except OSError:
            pass
        raise


def resolve_install_dir() -> Path:
    """Return the active NSIS installation directory, or the standard per-user default."""
    if getattr(sys, "frozen", False):
        exe_dir = Path(sys.executable).resolve().parent
        if (exe_dir / "Uninstall.exe").exists() or (exe_dir / "_internal").exists():
            return exe_dir
    return Path(os.environ.get("LOCALAPPDATA") or str(Path.home())) / "Programs" / "SproutDeskBuddy"


def build_nsis_update_command(
    installer_path: Path,
    install_dir: Path,
    wait_pid: int,
    launch_minimized: bool = False,
) -> str:
    """Build silent NSIS upgrade command string. /D= MUST be last and unquoted per NSIS spec."""
    min_flag = " /MINIMIZED" if launch_minimized else ""
    return f'"{installer_path}" /S /UPDATE{min_flag} /WAITPID={int(wait_pid)} /D={install_dir}'


def apply_windows_exe_update(installer_url: str, launch_minimized: bool = False) -> dict[str, Any]:
    """Download SproutSetup.exe, verify PE header/size, and launch silent NSIS upgrade + relaunch."""
    if not getattr(sys, "frozen", False):
        return {
            "ok": False,
            "error": "You are running from Python source. Run SproutSetup.exe or git pull to update.",
        }
    if not installer_url:
        return {"ok": False, "error": "Release does not include a SproutSetup.exe installer download."}

    install_dir = resolve_install_dir()
    tmp_dir = Path(tempfile.gettempdir()) / "SproutUpdater"
    tmp_dir.mkdir(parents=True, exist_ok=True)
    target_path = tmp_dir / f"SproutSetup_update_{os.getpid()}_{int(time.time())}.exe"

    try:
        downloaded = download_file(installer_url, target_path, timeout=120.0)
        if not downloaded.exists():
            raise IOError("Downloaded installer file is missing.")
        size = downloaded.stat().st_size
        if size < 1_000_000:
            raise IOError(f"Downloaded installer looks too small ({size} bytes).")
        with open(downloaded, "rb") as f:
            magic = f.read(2)
        if magic != b"MZ":
            raise IOError("Downloaded file is not a valid Windows executable.")

        cmd_str = build_nsis_update_command(
            installer_path=downloaded,
            install_dir=install_dir,
            wait_pid=os.getpid(),
            launch_minimized=launch_minimized,
        )
        log.info("Launching NSIS silent update (%d bytes): %s", size, cmd_str)
        subprocess.Popen(
            cmd_str,
            creationflags=subprocess.CREATE_NEW_PROCESS_GROUP | subprocess.DETACHED_PROCESS,
            close_fds=True,
        )
        return {"ok": True, "restarting": True, "message": "Installer downloaded! Upgrading & restarting Sprout..."}
    except Exception as exc:
        log.warning("Windows installer update failed: %s", exc)
        return {"ok": False, "error": f"Update failed: {exc}"}


apply_windows_installer_update = apply_windows_exe_update


def list_serial_ports() -> list[dict[str, Any]]:
    ports = []
    for p in serial.tools.list_ports.comports():
        desc = f"{p.description} {p.manufacturer or ''} {p.hwid}".upper()
        is_ch340 = any(k in desc for k in ("CH340", "1A86:7523", "USB-SERIAL", "CP210"))
        ports.append({
            "port": p.device,
            "description": p.description or p.device,
            "recommended": is_ch340,
        })
    ports.sort(key=lambda x: (not x["recommended"], x["port"]))
    return ports


def flash_merged_firmware_usb(port: str, bin_path: Path, no_reset: bool = True) -> dict[str, Any]:
    """Flash a merged single-file ESP32 image at 0x0 using bundled esptool."""
    if not port:
        return {"ok": False, "error": "Select a USB COM port first."}
    if not bin_path.exists():
        return {"ok": False, "error": f"Firmware file not found: {bin_path}"}

    try:
        import esptool  # Bundled into Sprout.exe via PyInstaller
    except ImportError:
        return {"ok": False, "error": "esptool is not installed in this environment."}

    args = [
        "--chip", "esp32",
        "--port", port,
        "--baud", "460800",
        "--before", "no-reset" if no_reset else "default-reset",
        "--after", "hard-reset",
        "write-flash", "-z",
        "--flash-mode", "dio",
        "--flash-freq", "40m",
        "--flash-size", "4MB",
        "0x0", str(bin_path),
    ]

    buf = io.StringIO()
    try:
        with redirect_stdout(buf), redirect_stderr(buf):
            esptool.main(args)
        return {
            "ok": True,
            "message": f"Flashed Sprout cleanly onto {port}! Cube is rebooting now.",
            "log": buf.getvalue()[-800:],
        }
    except SystemExit as exc:
        out = buf.getvalue()
        if exc.code == 0:
            return {"ok": True, "message": f"Flashed Sprout cleanly onto {port}!", "log": out[-800:]}
        return {"ok": False, "error": _friendly_flash_error(out), "log": out[-800:]}
    except Exception as exc:
        out = buf.getvalue()
        return {"ok": False, "error": _friendly_flash_error(f"{exc}\n{out}"), "log": out[-800:]}


def _friendly_flash_error(raw: str) -> str:
    low = raw.lower()
    if "wrong boot mode" in low or "failed to connect" in low or "timed out waiting for packet" in low:
        return (
            "Cube wasn't in bootloader mode yet. Unplug USB-C, bridge the 2 BOOT pads on the back of the PCB, "
            "plug USB-C in for 1 second, release the bridge (screen stays dark), and click Flash again!"
        )
    if "could not open" in low or "access is denied" in low:
        return "Could not open COM port. Make sure no other serial monitor is open and the cable is seated firmly."
    return raw.strip().splitlines()[-1] if raw.strip() else "USB flashing failed."
