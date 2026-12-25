"""Local Windows CPU/RAM/GPU telemetry & fullscreen game detector (stdlib only)."""
from __future__ import annotations

import ctypes
import ctypes.wintypes as wt
from pathlib import Path
from typing import Any

# CPU tracking via GetSystemTimes delta
class _FILETIME(ctypes.Structure):
    _fields_ = [("dwLowDateTime", wt.DWORD), ("dwHighDateTime", wt.DWORD)]


class _MEMORYSTATUSEX(ctypes.Structure):
    _fields_ = [
        ("dwLength", wt.DWORD),
        ("dwMemoryLoad", wt.DWORD),
        ("ullTotalPhys", ctypes.c_uint64),
        ("ullAvailPhys", ctypes.c_uint64),
        ("ullTotalPageFile", ctypes.c_uint64),
        ("ullAvailPageFile", ctypes.c_uint64),
        ("ullTotalVirtual", ctypes.c_uint64),
        ("ullAvailVirtual", ctypes.c_uint64),
        ("ullAvailExtendedVirtual", ctypes.c_uint64),
    ]


class _PDH_FMT_COUNTERVALUE(ctypes.Structure):
    _fields_ = [
        ("CStatus", wt.DWORD),
        ("doubleValue", ctypes.c_double),
    ]


class _PDH_FMT_COUNTERVALUE_ITEM_W(ctypes.Structure):
    _fields_ = [
        ("szName", wt.LPWSTR),
        ("FmtValue", _PDH_FMT_COUNTERVALUE),
    ]


_IGNORED_GAME_EXES = {
    "explorer.exe",
    "shellexperiencehost.exe",
    "startmenuexperiencehost.exe",
    "sprout.exe",
    "searchhost.exe",
    "lockapp.exe",
    "applicationframehost.exe",
    "dwm.exe",
}

_ACRONYMS = {"gta", "cs2", "csgo", "repo", "pubg", "rdr2", "ffxiv", "wow", "lol", "obs", "vr"}

_last_idle = 0
_last_kernel = 0
_last_user = 0
_cpu_initialized = False

# Optional PDH GPU query state
_pdh_query: Any = None
_pdh_counter: Any = None
_pdh_failed = False

# Cached last readings so idle polls can skip PDH allocations
_last_cpu = 0
_last_ram = 0
_last_gpu = -1


def _ft_to_int(ft: _FILETIME) -> int:
    return (int(ft.dwHighDateTime) << 32) | int(ft.dwLowDateTime)


def _read_cpu_pct() -> int:
    global _last_idle, _last_kernel, _last_user, _cpu_initialized
    try:
        idle = _FILETIME()
        kernel = _FILETIME()
        user = _FILETIME()
        if not ctypes.windll.kernel32.GetSystemTimes(
            ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user)
        ):
            return 0
        i_val = _ft_to_int(idle)
        k_val = _ft_to_int(kernel)
        u_val = _ft_to_int(user)
        if not _cpu_initialized:
            _last_idle, _last_kernel, _last_user = i_val, k_val, u_val
            _cpu_initialized = True
            return 0
        d_idle = i_val - _last_idle
        d_kernel = k_val - _last_kernel
        d_user = u_val - _last_user
        _last_idle, _last_kernel, _last_user = i_val, k_val, u_val
        total = d_kernel + d_user
        if total <= 0:
            return 0
        busy = max(0, total - d_idle)
        return max(0, min(100, int(round((busy * 100.0) / total))))
    except Exception:
        return 0


def _read_ram_pct() -> int:
    try:
        ms = _MEMORYSTATUSEX()
        ms.dwLength = ctypes.sizeof(_MEMORYSTATUSEX)
        if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(ms)):
            return max(0, min(100, int(ms.dwMemoryLoad)))
    except Exception:
        pass
    return 0


def _read_gpu_pct() -> int:
    global _pdh_query, _pdh_counter, _pdh_failed
    if _pdh_failed:
        return -1
    try:
        pdh = ctypes.windll.pdh
        if _pdh_query is None:
            q = ctypes.c_void_p()
            if pdh.PdhOpenQueryW(None, 0, ctypes.byref(q)) != 0:
                _pdh_failed = True
                return -1
            c = ctypes.c_void_p()
            path = r"\GPU Engine(*engtype_3D)\Utilization Percentage"
            if pdh.PdhAddEnglishCounterW(q, path, 0, ctypes.byref(c)) != 0:
                pdh.PdhCloseQuery(q)
                _pdh_failed = True
                return -1
            pdh.PdhCollectQueryData(q)
            _pdh_query = q
            _pdh_counter = c
            return -1

        if pdh.PdhCollectQueryData(_pdh_query) != 0:
            return -1

        buf_size = wt.DWORD(0)
        item_count = wt.DWORD(0)
        PDH_FMT_DOUBLE = 0x00000200
        PDH_MORE_DATA = 0x800007D2
        status = pdh.PdhGetFormattedCounterArrayW(
            _pdh_counter, PDH_FMT_DOUBLE, ctypes.byref(buf_size), ctypes.byref(item_count), None
        ) & 0xFFFFFFFF
        if status != PDH_MORE_DATA and status != 0:
            return -1
        if buf_size.value == 0:
            return 0
        raw_buf = ctypes.create_string_buffer(buf_size.value)
        status = pdh.PdhGetFormattedCounterArrayW(
            _pdh_counter, PDH_FMT_DOUBLE, ctypes.byref(buf_size), ctypes.byref(item_count), raw_buf
        ) & 0xFFFFFFFF
        if status != 0:
            return -1
        items = ctypes.cast(raw_buf, ctypes.POINTER(_PDH_FMT_COUNTERVALUE_ITEM_W))
        total = 0.0
        for idx in range(item_count.value):
            val = items[idx].FmtValue.doubleValue
            if val > 0.0:
                total += val
        return max(0, min(100, int(round(total))))
    except Exception:
        _pdh_failed = True
        return -1


def _format_game_name(exe_name: str) -> str:
    stem = Path(exe_name).stem.replace("_", " ").replace("-", " ").strip()
    if not stem:
        return ""
    words = []
    for w in stem.split():
        low = w.lower()
        if low in _ACRONYMS:
            words.append(w.upper())
        elif w.isupper() and len(w) <= 5:
            words.append(w)
        else:
            words.append(w.capitalize())
    return " ".join(words)[:20]


def _get_foreground_exe() -> str:
    try:
        user32 = ctypes.windll.user32
        kernel32 = ctypes.windll.kernel32
        hwnd = user32.GetForegroundWindow()
        if not hwnd:
            return ""
        pid = wt.DWORD(0)
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if not pid.value:
            return ""
        PROCESS_QUERY_LIMITED_INFORMATION = 0x1000
        hproc = kernel32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, False, pid.value)
        if not hproc:
            return ""
        try:
            buf_len = wt.DWORD(512)
            buf = ctypes.create_unicode_buffer(buf_len.value)
            if kernel32.QueryFullProcessImageNameW(hproc, 0, buf, ctypes.byref(buf_len)):
                return Path(buf.value).name.lower()
        finally:
            kernel32.CloseHandle(hproc)
    except Exception:
        pass
    return ""


def _read_fullscreen_game() -> tuple[bool, str]:
    try:
        state = ctypes.c_int(0)
        if ctypes.windll.shell32.SHQueryUserNotificationState(ctypes.byref(state)) != 0:
            return (False, "")
        # 2=QUNS_BUSY, 3=QUNS_RUNNING_D3D_FULL_SCREEN, 4=QUNS_PRESENTATION_MODE
        if state.value not in (2, 3, 4):
            return (False, "")
        exe = _get_foreground_exe()
        if not exe or exe in _IGNORED_GAME_EXES:
            return (False, "")
        return (True, _format_game_name(exe))
    except Exception:
        return (False, "")


def get_system_stats(include_perf: bool = True) -> dict[str, Any]:
    """Return local PC CPU%, RAM%, GPU%, and fullscreen/game auto-quiet state."""
    global _last_cpu, _last_ram, _last_gpu
    if include_perf:
        _last_cpu = _read_cpu_pct()
        _last_ram = _read_ram_pct()
        gpu_val = _read_gpu_pct()
        if gpu_val >= 0 or _last_gpu < 0:
            _last_gpu = gpu_val
    fullscreen, game_name = _read_fullscreen_game()
    return {
        "cpu": _last_cpu,
        "ram": _last_ram,
        "gpu": _last_gpu,
        "fullscreen": fullscreen,
        "game_name": game_name,
    }
