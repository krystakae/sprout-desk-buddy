"""Sprout Desk Buddy: Windows Companion App (pywebview + pystray)."""
from __future__ import annotations

import ctypes
import json
import logging
import os
import shutil
import sys
import tempfile
import threading
import time
from collections import deque
from pathlib import Path
from typing import Any, Callable

import pystray
import webview
from PIL import Image, ImageDraw

from api import APP_DIR, SproutApi

logger = logging.getLogger("sprout.ui")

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
    initial_loaded = {"flag": False}
    needs_surface_refresh = {"flag": False}
    system_events_attached = {"flag": False}
    ui_fail_streak = {"count": 0}
    tray_ref: list[pystray.Icon] = []
    push_lock = threading.Lock()
    recovery_lock = threading.Lock()
    reload_timestamps: deque[float] = deque()
    wired_wv_ids: set[int] = set()
    wired_core_ids: set[int] = set()
    handler_refs: list[Any] = []
    sys_event_handlers: dict[str, Any] = {}
    extra_temp_dirs: list[str] = []
    win_env: dict[str, Any] = {}

    def _load_win_webview_env() -> dict[str, Any]:
        if win_env or sys.platform != "win32":
            return win_env
        try:
            import clr  # type: ignore
            from webview.platforms import edgechromium as Chromium  # type: ignore
            from webview.util import interop_dll_path  # type: ignore

            clr.AddReference("System.Windows.Forms")
            clr.AddReference("System.Threading")
            clr.AddReference("System.Reflection")
            clr.AddReference(interop_dll_path("Microsoft.Web.WebView2.Core.dll"))
            clr.AddReference(interop_dll_path("Microsoft.Web.WebView2.WinForms.dll"))

            import System.Windows.Forms as WinForms  # type: ignore
            from Microsoft.Win32 import PowerModes, SessionSwitchReason, SystemEvents  # type: ignore
            from System import Action, Func, Object, String, Uri  # type: ignore
            from System.Reflection import BindingFlags  # type: ignore
            from System.Threading.Tasks import Task  # type: ignore

            win_env.update(
                {
                    "clr": clr,
                    "Chromium": Chromium,
                    "WinForms": WinForms,
                    "SystemEvents": SystemEvents,
                    "PowerModes": PowerModes,
                    "SessionSwitchReason": SessionSwitchReason,
                    "Action": Action,
                    "Func": Func,
                    "Object": Object,
                    "String": String,
                    "Uri": Uri,
                    "BindingFlags": BindingFlags,
                    "Task": Task,
                }
            )
        except Exception as exc:
            logger.warning("Could not load WebView2 recovery bindings: %s", exc)
        return win_env

    def _get_form() -> Any:
        if not window_ref:
            return None
        return getattr(window_ref[0], "native", None)

    def _run_on_ui(fn: Callable[[], Any], wait: bool = True) -> tuple[bool, Any]:
        env = _load_win_webview_env()
        form = _get_form()
        if not env or form is None or quitting["flag"]:
            return (False, "unavailable")
        try:
            if form.IsDisposed or not form.IsHandleCreated:
                return (False, "disposed")
            if not form.InvokeRequired:
                return (True, fn())
            if wait:
                res = form.Invoke(env["Func"][env["Object"]](lambda: fn()))
                return (True, res)
            form.BeginInvoke(env["Action"](lambda: fn()))
            return (True, None)
        except Exception as exc:
            return (False, str(exc))

    def _exec_js_safe(script: str, timeout_s: float = 2.5) -> tuple[bool, Any]:
        if not window_ref or quitting["flag"]:
            return (False, "unavailable")
        env = _load_win_webview_env()
        form = _get_form()
        if not env or form is None:
            try:
                return (True, window_ref[0].evaluate_js(script))
            except Exception as exc:
                return (False, str(exc))

        done_ev = threading.Event()
        out: dict[str, Any] = {"ok": False, "val": None, "err": ""}

        def _on_done(task: Any) -> None:
            try:
                if task.IsCanceled:
                    out["err"] = "canceled"
                elif task.IsFaulted:
                    out["err"] = str(task.Exception) if task.Exception is not None else "faulted"
                else:
                    raw = task.Result
                    if raw is None:
                        out["err"] = "null_result"
                    else:
                        try:
                            out["val"] = json.loads(raw)
                        except Exception:
                            out["val"] = raw
                        out["ok"] = True
            except Exception as exc:
                out["err"] = str(exc)
            finally:
                done_ev.set()

        def _invoke() -> None:
            try:
                if quitting["flag"] or form.IsDisposed:
                    out["err"] = "disposed"
                    done_ev.set()
                    return
                wv = getattr(form, "webview", None)
                if wv is None or wv.IsDisposed:
                    out["err"] = "no_webview"
                    done_ev.set()
                    return
                core = wv.CoreWebView2
                if core is None:
                    out["err"] = "no_core"
                    done_ev.set()
                    return
                core.ExecuteScriptAsync(script).ContinueWith(
                    env["Action"][env["Task"][env["String"]]](_on_done)
                )
            except Exception as exc:
                out["err"] = str(exc)
                done_ev.set()

        try:
            if form.IsDisposed or not form.IsHandleCreated:
                return (False, "disposed")
            form.BeginInvoke(env["Action"](_invoke))
        except Exception as exc:
            return (False, str(exc))

        if not done_ev.wait(timeout_s):
            return (False, "timeout")
        return (bool(out["ok"]), out["val"] if out["ok"] else out["err"])

    def _is_form_visible_and_unminimized() -> bool:
        env = _load_win_webview_env()
        if not env:
            return bool(window_visible["flag"])

        def _check() -> bool:
            form = _get_form()
            if form is None or form.IsDisposed:
                return False
            return bool(form.Visible) and form.WindowState != env["WinForms"].FormWindowState.Minimized

        ok, val = _run_on_ui(_check, wait=True)
        return bool(ok and val)

    def _nudge_webview_surface() -> bool:
        env = _load_win_webview_env()
        form = _get_form()
        if not env or form is None or form.IsDisposed:
            return False
        if not form.Visible or form.WindowState == env["WinForms"].FormWindowState.Minimized:
            return False
        wv = getattr(form, "webview", None)
        if wv is None or wv.IsDisposed:
            return False
        try:
            field = env["clr"].GetClrType(wv.GetType()).GetField(
                "_coreWebView2Controller",
                env["BindingFlags"].Instance | env["BindingFlags"].NonPublic,
            )
            controller = field.GetValue(wv) if field is not None else None
            if controller is not None:
                controller.IsVisible = False
                controller.IsVisible = True
                controller.NotifyParentWindowPositionChanged()
            else:
                wv.Visible = False
                wv.Visible = True
            wv.SuspendLayout()
            wv.ResumeLayout(True)
            form.PerformLayout()
            wv.Invalidate(True)
            wv.Update()
            form.Invalidate(True)
            form.Update()
            return True
        except Exception as exc:
            logger.warning("WebView2 surface refresh failed: %s", exc)
            return False

    def _reload_webview_on_ui() -> bool:
        env = _load_win_webview_env()
        form = _get_form()
        if not env or form is None or form.IsDisposed:
            return False
        wv = getattr(form, "webview", None)
        if wv is None or wv.IsDisposed:
            return False
        try:
            core = wv.CoreWebView2
            if core is None:
                return False
            src = ""
            try:
                src = str(wv.Source or "")
            except Exception:
                src = ""
            if not src or src.lower().startswith("about:blank"):
                wv.Source = env["Uri"](UI_INDEX.as_uri())
            else:
                core.Reload()
            return True
        except Exception as exc:
            logger.warning("WebView2 Reload failed: %s", exc)
            return False

    def _allow_reload_attempt() -> bool:
        now = time.monotonic()
        while reload_timestamps and (now - reload_timestamps[0]) > 60.0:
            reload_timestamps.popleft()
        if len(reload_timestamps) >= 5:
            logger.warning("WebView2 recovery rate limit reached (5 attempts in 60s); pausing retries")
            return False
        reload_timestamps.append(now)
        return True

    def _recreate_webview_control(reason: str) -> bool:
        env = _load_win_webview_env()
        form = _get_form()
        if not env or form is None or form.IsDisposed or quitting["flag"]:
            return False
        logger.warning("Recreating WebView2 control (reason=%s)", reason)
        try:
            old_wv = getattr(form, "webview", None)
            if old_wv is not None:
                try:
                    form.Controls.Remove(old_wv)
                except Exception:
                    pass
                try:
                    old_wv.Dispose()
                except Exception:
                    pass
            fresh_dir = tempfile.mkdtemp(prefix="sprout_wv_")
            extra_temp_dirs.append(fresh_dir)
            new_browser = env["Chromium"].EdgeChrome(form, window_ref[0], fresh_dir)
            form.browser = new_browser
            form.webview = new_browser.webview
            _attach_webview_hooks_on_ui()
            form.PerformLayout()
            form.Invalidate(True)
            form.Update()
            return True
        except Exception as exc:
            logger.exception("Failed to recreate WebView2 control: %s", exc)
            return False

    def _attach_core_handlers_on_ui(wv: Any) -> None:
        if wv is None or wv.IsDisposed:
            return
        try:
            core = wv.CoreWebView2
            if core is None:
                return
            cid = int(core.GetHashCode())
            if cid in wired_core_ids:
                return
            wired_core_ids.add(cid)

            def _on_process_failed(_sender: Any, args: Any) -> None:
                try:
                    kind_name = str(args.ProcessFailedKind)
                except Exception:
                    kind_name = "Unknown"
                try:
                    reason_str = str(args.Reason)
                except Exception:
                    reason_str = "Unknown"
                try:
                    exit_code = int(args.ExitCode)
                except Exception:
                    exit_code = -1
                logger.warning(
                    "WebView2 ProcessFailed: kind=%s reason=%s exit_code=%s",
                    kind_name,
                    reason_str,
                    exit_code,
                )
                if "BrowserProcessExited" in kind_name:
                    _schedule_recovery(f"ProcessFailed:{kind_name}", delay_s=0.3, force_recreate=True)
                elif kind_name in ("RenderProcessExited", "RenderProcessUnresponsive", "FrameRenderProcessExited"):
                    _schedule_recovery(f"ProcessFailed:{kind_name}", delay_s=0.2, force_reload=True)
                else:
                    _schedule_recovery(f"ProcessFailed:{kind_name}", delay_s=0.5, force_reload=False)

            handler_refs.append(_on_process_failed)
            core.ProcessFailed += _on_process_failed
            logger.info("CoreWebView2 ProcessFailed handler attached")
        except Exception as exc:
            logger.warning("Could not attach CoreWebView2.ProcessFailed handler: %s", exc)

    def _attach_webview_hooks_on_ui() -> None:
        form = _get_form()
        if form is None or form.IsDisposed:
            return
        wv = getattr(form, "webview", None)
        if wv is None or wv.IsDisposed:
            return
        try:
            wid = int(wv.GetHashCode())
            if wid not in wired_wv_ids:
                wired_wv_ids.add(wid)

                def _on_core_init(sender: Any, args: Any) -> None:
                    try:
                        if args.IsSuccess:
                            _attach_core_handlers_on_ui(sender)
                        else:
                            logger.error(
                                "WebView2 init failed during recovery: %s",
                                getattr(args, "InitializationException", "unknown"),
                            )
                    except Exception as exc:
                        logger.warning("Error in CoreWebView2InitializationCompleted hook: %s", exc)

                handler_refs.append(_on_core_init)
                wv.CoreWebView2InitializationCompleted += _on_core_init
            _attach_core_handlers_on_ui(wv)
        except Exception as exc:
            logger.warning("Could not attach WebView2 init hooks: %s", exc)

    def _check_and_recover_ui(
        reason: str,
        force_reload: bool = False,
        force_recreate: bool = False,
    ) -> None:
        if quitting["flag"] or not window_ref:
            return
        if not recovery_lock.acquire(blocking=False):
            return
        try:
            if quitting["flag"]:
                return
            if force_recreate:
                if _allow_reload_attempt():
                    _run_on_ui(lambda: _recreate_webview_control(reason), wait=True)
                return

            if (not window_visible["flag"] or not _is_form_visible_and_unminimized()) and not force_reload:
                needs_surface_refresh["flag"] = True
                return

            needs_surface_refresh["flag"] = False

            if force_reload:
                if not _allow_reload_attempt():
                    return
                logger.warning("Reloading WebView2 UI (reason=%s)", reason)
                ok_rel, reloaded = _run_on_ui(_reload_webview_on_ui, wait=True)
                if not (ok_rel and reloaded):
                    _run_on_ui(lambda: _recreate_webview_control(f"{reason}:no_core"), wait=True)
                    return
                time.sleep(2.5)
                if quitting["flag"]:
                    return
                ok_h, val_h = _exec_js_safe(
                    "window.__sproutHealthCheck ? window.__sproutHealthCheck() : 'no_fn'",
                    timeout_s=2.5,
                )
                if not (ok_h and val_h == "ok"):
                    logger.warning(
                        "WebView2 health check failed after reload (reason=%s ok=%s val=%s); recreating control",
                        reason,
                        ok_h,
                        val_h,
                    )
                    if _allow_reload_attempt():
                        _run_on_ui(lambda: _recreate_webview_control(f"{reason}:reload_failed"), wait=True)
                    return
                _run_on_ui(_nudge_webview_surface, wait=True)
                push_to_ui(api.get_state())
                logger.info("WebView2 UI recovered after reload (reason=%s)", reason)
                return

            _run_on_ui(_nudge_webview_surface, wait=True)
            ok_h, val_h = _exec_js_safe(
                "window.__sproutHealthCheck ? window.__sproutHealthCheck() : 'no_fn'",
                timeout_s=2.5,
            )
            if ok_h and val_h == "ok":
                ui_fail_streak["count"] = 0
                push_to_ui(api.get_state())
                logger.info("WebView2 surface refreshed cleanly (reason=%s)", reason)
                return

            logger.warning(
                "WebView2 health check failed (reason=%s ok=%s val=%s); reloading UI",
                reason,
                ok_h,
                val_h,
            )
            if not _allow_reload_attempt():
                return
            ok_rel, reloaded = _run_on_ui(_reload_webview_on_ui, wait=True)
            if not (ok_rel and reloaded):
                _run_on_ui(lambda: _recreate_webview_control(f"{reason}:no_core"), wait=True)
                return
            time.sleep(2.5)
            if quitting["flag"]:
                return
            ok_h2, val_h2 = _exec_js_safe(
                "window.__sproutHealthCheck ? window.__sproutHealthCheck() : 'no_fn'",
                timeout_s=2.5,
            )
            if not (ok_h2 and val_h2 == "ok"):
                logger.warning(
                    "WebView2 health check still failing after reload (reason=%s ok=%s val=%s); recreating control",
                    reason,
                    ok_h2,
                    val_h2,
                )
                if _allow_reload_attempt():
                    _run_on_ui(lambda: _recreate_webview_control(f"{reason}:reload_failed"), wait=True)
                return
            _run_on_ui(_nudge_webview_surface, wait=True)
            push_to_ui(api.get_state())
            logger.info("WebView2 UI recovered via reload (reason=%s)", reason)
        finally:
            recovery_lock.release()

    def _schedule_recovery(
        reason: str,
        delay_s: float = 0.0,
        force_reload: bool = False,
        force_recreate: bool = False,
    ) -> None:
        def _worker() -> None:
            if delay_s > 0:
                time.sleep(delay_s)
            if quitting["flag"]:
                return
            _check_and_recover_ui(reason, force_reload=force_reload, force_recreate=force_recreate)

        threading.Thread(target=_worker, daemon=True).start()

    def _detach_system_events() -> None:
        if not system_events_attached["flag"]:
            return
        system_events_attached["flag"] = False
        env = _load_win_webview_env()
        if not env:
            return
        se = env["SystemEvents"]
        try:
            if "power" in sys_event_handlers:
                se.PowerModeChanged -= sys_event_handlers["power"]
        except Exception:
            pass
        try:
            if "session" in sys_event_handlers:
                se.SessionSwitch -= sys_event_handlers["session"]
        except Exception:
            pass
        try:
            if "display" in sys_event_handlers:
                se.DisplaySettingsChanged -= sys_event_handlers["display"]
        except Exception:
            pass

    def _cleanup_extra_temp_dirs() -> None:
        for path in extra_temp_dirs:
            try:
                shutil.rmtree(path, ignore_errors=True)
            except Exception:
                pass

    def _attach_recovery_hooks() -> None:
        env = _load_win_webview_env()
        if not env:
            return
        form = None
        for _ in range(50):
            if quitting["flag"]:
                return
            cand = _get_form()
            if cand is not None:
                try:
                    if not cand.IsDisposed and cand.IsHandleCreated:
                        form = cand
                        break
                except Exception:
                    pass
            time.sleep(0.1)
        if form is None:
            logger.warning("Timed out waiting for WinForms handle; WebView2 recovery hooks delayed")

        ok_wv, err_wv = _run_on_ui(_attach_webview_hooks_on_ui, wait=True)
        if not ok_wv:
            logger.warning("Failed to attach WebView2 init hooks: %s", err_wv)

        if form is not None:
            def _attach_form_activated() -> None:
                if form.IsDisposed:
                    return

                def _on_activated(_sender: Any, _args: Any) -> None:
                    if needs_surface_refresh["flag"] and not quitting["flag"]:
                        _schedule_recovery("window_activated_after_sleep", delay_s=0.15)

                handler_refs.append(_on_activated)
                form.Activated += _on_activated

            ok_act, err_act = _run_on_ui(_attach_form_activated, wait=True)
            if not ok_act:
                logger.warning("Failed to attach WinForms Activated hook: %s", err_act)

        if not system_events_attached["flag"]:
            se = env["SystemEvents"]
            power_modes = env["PowerModes"]
            session_reasons = env["SessionSwitchReason"]

            def _on_power_mode_changed(_sender: Any, args: Any) -> None:
                try:
                    mode = args.Mode
                    if mode == power_modes.Suspend:
                        logger.info("System entering sleep")
                        needs_surface_refresh["flag"] = True
                        threading.Thread(
                            target=lambda: _exec_js_safe(
                                "window.setPreviewPaused && window.setPreviewPaused(true);",
                                timeout_s=0.5,
                            ),
                            daemon=True,
                        ).start()
                    elif mode == power_modes.Resume:
                        logger.info("System resumed from sleep")
                        needs_surface_refresh["flag"] = True
                        _schedule_recovery("power_resume", delay_s=1.5)
                        _schedule_recovery("power_resume_verify", delay_s=6.0)
                except Exception as exc:
                    logger.warning("Error in PowerModeChanged handler: %s", exc)

            def _on_session_switch(_sender: Any, args: Any) -> None:
                try:
                    reason = args.Reason
                    if reason in (
                        session_reasons.SessionUnlock,
                        session_reasons.ConsoleConnect,
                        session_reasons.RemoteConnect,
                    ):
                        logger.info("Session switch event: %s", reason)
                        needs_surface_refresh["flag"] = True
                        _schedule_recovery(f"session_{reason}", delay_s=0.8)
                except Exception as exc:
                    logger.warning("Error in SessionSwitch handler: %s", exc)

            def _on_display_settings_changed(_sender: Any, _args: Any) -> None:
                logger.info("Display settings changed; scheduling WebView2 refresh")
                needs_surface_refresh["flag"] = True
                _schedule_recovery("display_changed", delay_s=0.8)

            sys_event_handlers["power"] = _on_power_mode_changed
            sys_event_handlers["session"] = _on_session_switch
            sys_event_handlers["display"] = _on_display_settings_changed
            se.PowerModeChanged += _on_power_mode_changed
            se.SessionSwitch += _on_session_switch
            se.DisplaySettingsChanged += _on_display_settings_changed
            system_events_attached["flag"] = True

        logger.info("WebView2 sleep and crash recovery hooks active")

    def push_to_ui(state: dict[str, Any]) -> None:
        if not window_ref or not window_visible["flag"] or quitting["flag"]:
            return
        if not push_lock.acquire(blocking=False):
            return
        try:
            payload = json.dumps(state)
            ok, err = _exec_js_safe(
                f"window.onSproutState && window.onSproutState({payload});",
                timeout_s=2.0,
            )
            if ok:
                ui_fail_streak["count"] = 0
            elif window_visible["flag"] and not quitting["flag"]:
                ui_fail_streak["count"] += 1
                if ui_fail_streak["count"] == 1:
                    logger.warning("UI state push failed: %s", err)
                if ui_fail_streak["count"] >= 2:
                    ui_fail_streak["count"] = 0
                    _schedule_recovery("push_js_failed", delay_s=0.2)
        except Exception as exc:
            logger.warning("Unexpected error pushing UI state: %s", exc)
        finally:
            push_lock.release()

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
                if sys.platform == "win32":
                    user32 = ctypes.windll.user32
                    hwnd = user32.FindWindowW(None, "Sprout: Cozy Desk Buddy")
                    if hwnd:
                        user32.ShowWindow(hwnd, 9)
                        user32.SetForegroundWindow(hwnd)
            except Exception as exc:
                logger.warning("Error showing window: %s", exc)

            def _resume_and_sync() -> None:
                if quitting["flag"]:
                    return
                if needs_surface_refresh["flag"]:
                    _check_and_recover_ui("show_after_sleep")
                    return
                ok, err = _exec_js_safe(
                    "window.setPreviewPaused && window.setPreviewPaused(false);",
                    timeout_s=2.0,
                )
                if not ok:
                    logger.warning("Resume JS failed when showing window (%s); checking UI health", err)
                    _check_and_recover_ui("show_js_failed")
                    return
                push_to_ui(api.get_state())

            threading.Thread(target=_resume_and_sync, daemon=True).start()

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
        _detach_system_events()

        def _force_exit_watchdog() -> None:
            time.sleep(2.5)
            _cleanup_extra_temp_dirs()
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
        _cleanup_extra_temp_dirs()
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
                _exec_js_safe("window.setPreviewPaused && window.setPreviewPaused(true);", timeout_s=1.0)

            threading.Thread(target=_hide_to_tray, daemon=True).start()
            return False  # Cancel close and keep running in system tray

        quitting["flag"] = True
        _detach_system_events()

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
            _cleanup_extra_temp_dirs()

        threading.Thread(target=_shutdown_bg, daemon=True).start()
        return True

    def on_window_restored() -> None:
        if needs_surface_refresh["flag"] and not quitting["flag"]:
            _schedule_recovery("window_activated_after_sleep", delay_s=0.15)

    def on_window_loaded() -> None:
        if quitting["flag"]:
            return
        _run_on_ui(_attach_webview_hooks_on_ui, wait=False)
        if not initial_loaded["flag"]:
            initial_loaded["flag"] = True
            return

        def _resync_after_reload() -> None:
            logger.info("WebView2 UI reloaded; syncing state")
            paused_js = "false" if window_visible["flag"] else "true"
            _exec_js_safe(f"window.setPreviewPaused && window.setPreviewPaused({paused_js});", timeout_s=2.0)
            if window_visible["flag"]:
                push_to_ui(api.get_state())

        threading.Thread(target=_resync_after_reload, daemon=True).start()

    window.events.closing += on_closing
    window.events.restored += on_window_restored
    window.events.loaded += on_window_loaded

    def on_loaded() -> None:
        api.set_ui_visible(not start_minimized)
        if start_minimized:
            _exec_js_safe("window.setPreviewPaused && window.setPreviewPaused(true);", timeout_s=1.5)
        _attach_recovery_hooks()
        api.start()
        threading.Thread(target=setup_tray, daemon=True).start()
        threading.Thread(target=_watch_show_event, daemon=True).start()

    webview.start(func=on_loaded, gui="edgechromium", debug=False)


if __name__ == "__main__":
    main()
