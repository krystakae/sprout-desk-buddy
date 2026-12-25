"""Local Windows 'On Air' / Meeting detector using CapabilityAccessManager registry keys."""
from __future__ import annotations

import ctypes
import ctypes.wintypes as wt
import datetime
import winreg
from typing import Any

TH32CS_SNAPPROCESS = 0x00000002
_FILETIME_EPOCH_DIFF_100NS = 116444736000000000
_BOOT_SKEW_100NS = 600_000_000  # 60s skew allowance

_IGNORED_EXES = {
    "pipedown.exe",
    "krisp.exe",
    "nvidia broadcast.exe",
    "nvidiabroadcast.exe",
    "nvcontainer.exe",
    "voicemeeter.exe",
    "voicemeeterpro.exe",
    "voicemeeter8.exe",
    "voicemeeter8x64.exe",
    "steelseriessonar.exe",
    "elgatoaudio.exe",
    "wavelink.exe",
    "audiodg.exe",
    "svchost.exe",
    "searchhost.exe",
    "cortana.exe",
    "lghub_agent.exe",
}

_APP_MAP: dict[str, tuple[int, str]] = {
    "discord.exe": (100, "Discord"),
    "discordptb.exe": (100, "Discord"),
    "discordcanary.exe": (100, "Discord"),
    "zoom.exe": (95, "Zoom"),
    "ms-teams.exe": (95, "Teams"),
    "teams.exe": (95, "Teams"),
    "slack.exe": (90, "Slack"),
    "ciscocollabhost.exe": (90, "Webex"),
    "webex.exe": (90, "Webex"),
    "atmgr.exe": (90, "Webex"),
    "obs64.exe": (85, "On Air"),
    "obs32.exe": (85, "On Air"),
    "streamlabs obs.exe": (85, "On Air"),
    "chrome.exe": (70, "In a Call"),
    "msedge.exe": (70, "In a Call"),
    "firefox.exe": (70, "In a Call"),
    "brave.exe": (70, "In a Call"),
    "opera.exe": (70, "In a Call"),
}

_PACKAGED_KEYWORDS: tuple[tuple[str, int, str], ...] = (
    ("discord", 100, "Discord"),
    ("zoom", 95, "Zoom"),
    ("teams", 95, "Teams"),
    ("skype", 85, "Skype"),
    ("whatsapp", 80, "WhatsApp"),
)


class _PROCESSENTRY32W(ctypes.Structure):
    _fields_ = [
        ("dwSize", wt.DWORD),
        ("cntUsage", wt.DWORD),
        ("th32ProcessID", wt.DWORD),
        ("th32DefaultHeapID", ctypes.c_void_p),
        ("th32ModuleID", wt.DWORD),
        ("cntThreads", wt.DWORD),
        ("th32ParentProcessID", wt.DWORD),
        ("pcPriClassBase", wt.LONG),
        ("dwFlags", wt.DWORD),
        ("szExeFile", wt.WCHAR * 260),
    ]


def _get_boot_filetime() -> int:
    """Compute approximate Windows boot time as a UTC FILETIME (100ns ticks since 1601-01-01)."""
    now_utc = datetime.datetime.now(datetime.timezone.utc)
    unix_100ns = int(now_utc.timestamp() * 10_000_000)
    now_ft = unix_100ns + _FILETIME_EPOCH_DIFF_100NS
    uptime_ms = int(ctypes.windll.kernel32.GetTickCount64())
    return now_ft - (uptime_ms * 10_000)


def _get_running_exes() -> set[str]:
    """Return lowercased executable basenames of currently running Windows processes."""
    running: set[str] = set()
    kernel32 = ctypes.windll.kernel32
    snap = kernel32.CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
    if snap == -1 or snap == 0:
        return running
    try:
        pe = _PROCESSENTRY32W()
        pe.dwSize = ctypes.sizeof(_PROCESSENTRY32W)
        if kernel32.Process32FirstW(snap, ctypes.byref(pe)):
            while True:
                name = pe.szExeFile.lower()
                if name:
                    running.add(name)
                if not kernel32.Process32NextW(snap, ctypes.byref(pe)):
                    break
    finally:
        kernel32.CloseHandle(snap)
    return running


def _classify_non_packaged(exe_name: str, is_cam: bool) -> tuple[int, str]:
    hit = _APP_MAP.get(exe_name)
    if hit is not None:
        return hit
    return (60, "On Camera") if is_cam else (50, "Voice Chat")


def _classify_packaged(pkg_name: str, is_cam: bool) -> tuple[int, str] | None:
    low = pkg_name.lower()
    for kw, prio, label in _PACKAGED_KEYWORDS:
        if kw in low:
            return (prio, label)
    if is_cam:
        return (60, "On Camera")
    return None


def _collect_candidates(cap: str, min_start_ft: int) -> list[tuple[bool, bool, str]]:
    """Collect active ConsentStore entries before touching process enumeration."""
    is_cam = cap == "webcam"
    base = rf"Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\{cap}"
    cands: list[tuple[bool, bool, str]] = []

    for sub in ("", r"\NonPackaged"):
        is_non_pkg = sub == r"\NonPackaged"
        try:
            with winreg.OpenKey(winreg.HKEY_CURRENT_USER, base + sub) as root:
                i = 0
                while True:
                    try:
                        name = winreg.EnumKey(root, i)
                        i += 1
                    except OSError:
                        break
                    if name == "NonPackaged":
                        continue
                    try:
                        with winreg.OpenKey(root, name) as k:
                            start_ft, _ = winreg.QueryValueEx(k, "LastUsedTimeStart")
                            stop_ft, _ = winreg.QueryValueEx(k, "LastUsedTimeStop")
                    except OSError:
                        continue

                    if not (start_ft and stop_ft == 0 and start_ft >= min_start_ft):
                        continue

                    if is_non_pkg:
                        exe = name.split("#")[-1].lower()
                        if exe in _IGNORED_EXES:
                            continue
                        cands.append((is_cam, True, exe))
                    else:
                        cands.append((is_cam, False, name))
        except OSError:
            pass

    return cands


def get_call_status() -> dict[str, Any]:
    """Return local Windows mic/webcam call state without external APIs or hooks."""
    try:
        min_start_ft = _get_boot_filetime() - _BOOT_SKEW_100NS
        cands = _collect_candidates("microphone", min_start_ft) + _collect_candidates("webcam", min_start_ft)
        if not cands:
            return {"active": False, "app": "", "mic": False, "cam": False}

        # Only enumerate running processes when at least one non-packaged app looks active
        running = _get_running_exes() if any(is_non_pkg for _, is_non_pkg, _ in cands) else set()
        mic_active = False
        cam_active = False
        matches: list[tuple[int, str]] = []
        for is_cam, is_non_pkg, ident in cands:
            if is_non_pkg:
                if ident not in running:
                    continue
                cls = _classify_non_packaged(ident, is_cam)
            else:
                cls = _classify_packaged(ident, is_cam)
                if cls is None:
                    continue
            if is_cam:
                cam_active = True
            else:
                mic_active = True
            matches.append(cls)

        if not matches:
            return {"active": False, "app": "", "mic": False, "cam": False}
        matches.sort(key=lambda item: item[0], reverse=True)
        return {
            "active": True,
            "app": matches[0][1],
            "mic": mic_active,
            "cam": cam_active,
        }
    except Exception:
        return {"active": False, "app": "", "mic": False, "cam": False}
