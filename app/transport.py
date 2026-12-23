"""Unified USB Serial + Local Wi-Fi (mDNS / IP) transport for Sprout Desk Buddy."""
from __future__ import annotations

import json
import socket
import threading
import time
from typing import Any, Callable

import requests
import serial
import serial.tools.list_ports
from zeroconf import ServiceBrowser, ServiceListener, Zeroconf


class _MdnsListener(ServiceListener):
    def __init__(self, on_found: Callable[[str], None]):
        self._on_found = on_found

    def add_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        if "sprout" not in name.lower():
            return
        info = zc.get_service_info(type_, name, timeout=2000)
        if info and info.addresses:
            ip = socket.inet_ntoa(info.addresses[0])
            self._on_found(ip)

    def update_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        self.add_service(zc, type_, name)

    def remove_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        pass


class SproutTransport:
    """Auto-connects to Sprout over USB Serial (CH340) first, falling back to local Wi-Fi."""

    def __init__(self) -> None:
        self._lock = threading.RLock()
        self._ser: serial.Serial | None = None
        self._usb_port: str = ""
        self._wifi_host: str = ""
        self._manual_ip: str = ""
        self._mdns_ip: str = ""
        self._transport: str = "disconnected"  # "usb" | "wifi" | "disconnected"
        self._last_status: dict[str, Any] = {}
        self._last_event_seq: int = 0
        self._seq_initialized: bool = False
        self._probed_non_sprout_ports: set[str] = set()
        self._on_event: Callable[[dict[str, Any]], None] | None = None
        self._zc: Zeroconf | None = None
        self._browser: ServiceBrowser | None = None
        self._http = requests.Session()

    def start_mdns(self) -> None:
        if self._zc is not None:
            return
        try:
            self._zc = Zeroconf()
            self._browser = ServiceBrowser(
                self._zc, "_http._tcp.local.", _MdnsListener(self._set_mdns_ip)
            )
        except Exception:
            self._zc = None

    def stop(self) -> None:
        self._close_serial()
        if self._zc is not None:
            try:
                self._zc.close()
            except Exception:
                pass
            self._zc = None

    def set_event_callback(self, cb: Callable[[dict[str, Any]], None]) -> None:
        self._on_event = cb

    def set_manual_ip(self, ip: str) -> None:
        with self._lock:
            self._manual_ip = ip.strip()

    def _set_mdns_ip(self, ip: str) -> None:
        with self._lock:
            self._mdns_ip = ip

    @property
    def connection_info(self) -> dict[str, Any]:
        with self._lock:
            return {
                "transport": self._transport,
                "usb_port": self._usb_port if self._transport == "usb" else "",
                "wifi_host": self._wifi_host if self._transport == "wifi" else "",
                "mdns_ip": self._mdns_ip,
                "manual_ip": self._manual_ip,
                "connected": self._transport != "disconnected",
            }

    @property
    def last_status(self) -> dict[str, Any]:
        with self._lock:
            return dict(self._last_status)

    def _close_serial(self) -> None:
        if self._ser is not None:
            try:
                self._ser.close()
            except Exception:
                pass
            self._ser = None
            self._usb_port = ""

    def _candidate_usb_ports(self) -> list[str]:
        ports = list(serial.tools.list_ports.comports())
        preferred: list[str] = []
        others: list[str] = []
        for p in ports:
            desc = f"{p.description} {p.manufacturer or ''} {p.hwid}".upper()
            if "CH340" in desc or "1A86:7523" in desc or "CP210" in desc or "USB-SERIAL" in desc:
                preferred.append(p.device)
            elif "USB" in desc:
                others.append(p.device)
        return preferred + others

    def _try_open_usb(self) -> bool:
        # Check if already open and alive
        if self._ser is not None and self._ser.is_open:
            resp = self._send_serial_unlocked({"cmd": "ping"}, timeout=1.2)
            if resp and resp.get("event") == "pong":
                self._transport = "usb"
                return True
            self._close_serial()

        for port in self._candidate_usb_ports():
            try:
                ser = serial.Serial()
                ser.port = port
                ser.baudrate = 115200
                ser.timeout = 0.25
                ser.write_timeout = 1.0
                # Avoid resetting ESP32 when opening COM port!
                ser.dtr = False
                ser.rts = False
                ser.open()
                time.sleep(0.12)
                ser.reset_input_buffer()
                self._ser = ser
                self._usb_port = port
                resp = self._send_serial_unlocked({"cmd": "ping"}, timeout=1.5)
                if resp and resp.get("event") == "pong":
                    self._transport = "usb"
                    return True
                self._close_serial()
            except Exception:
                self._close_serial()
        return False

    def _wifi_candidates(self) -> list[str]:
        cands: list[str] = []
        for h in [self._wifi_host, self._mdns_ip, self._manual_ip, "sprout.local"]:
            h = (h or "").strip()
            if h and h not in cands:
                cands.append(h)
        return cands

    def _try_wifi(self) -> bool:
        for host in self._wifi_candidates():
            try:
                r = self._http.get(f"http://{host}/api/status", timeout=1.4)
                if r.status_code == 200:
                    data = r.json()
                    if data.get("event") == "status":
                        self._wifi_host = data.get("ip") or host
                        self._transport = "wifi"
                        self._ingest_status_unlocked(data)
                        return True
            except Exception:
                continue
        return False

    def ensure_connected(self) -> str:
        """Ensure we have an active USB or Wi-Fi connection. Prefers USB if plugged in."""
        with self._lock:
            if self._transport == "usb":
                if self._ser and self._ser.is_open:
                    return "usb"
                self._transport = "disconnected"

            # Always check USB first (seamless plug-in switching!)
            if self._try_open_usb():
                return "usb"

            if self._try_wifi():
                return "wifi"

            self._transport = "disconnected"
            return "disconnected"

    def poll_events_and_status(self) -> dict[str, Any] | None:
        """Drain unsolicited USB events or poll Wi-Fi status."""
        with self._lock:
            if self._transport == "usb":
                if self._ser is None or not self._ser.is_open:
                    self._transport = "disconnected"
                    return None
                # Drain any unsolicited touch events first
                try:
                    while self._ser.in_waiting > 0:
                        raw = self._ser.readline().decode("utf-8", errors="ignore").strip()
                        if not raw.startswith("{"):
                            continue
                        try:
                            msg = json.loads(raw)
                            self._handle_async_msg_unlocked(msg)
                        except json.JSONDecodeError:
                            pass
                except Exception:
                    self._close_serial()
                    self._transport = "disconnected"
                    return None

                st = self._send_serial_unlocked({"cmd": "get_status"}, timeout=1.4)
                if st and st.get("event") == "status":
                    self._ingest_status_unlocked(st)
                    return st
                self._close_serial()
                self._transport = "disconnected"
                return None

            if self._transport == "wifi":
                # Also opportunistically check if a newly plugged-in USB port is Sprout
                cand_ports = set(self._candidate_usb_ports())
                self._probed_non_sprout_ports &= cand_ports
                unprobed = cand_ports - self._probed_non_sprout_ports
                if unprobed:
                    if self._try_open_usb():
                        st = self._send_serial_unlocked({"cmd": "get_status"}, timeout=1.4)
                        if st and st.get("event") == "status":
                            self._ingest_status_unlocked(st)
                            return st
                    else:
                        self._probed_non_sprout_ports.update(unprobed)
                try:
                    r = self._http.get(f"http://{self._wifi_host}/api/status", timeout=2.0)
                    if r.status_code == 200:
                        st = r.json()
                        self._ingest_status_unlocked(st)
                        return st
                except Exception:
                    self._transport = "disconnected"
                return None

            # Disconnected: try connecting
            if self.ensure_connected() != "disconnected":
                return self.send_command({"cmd": "get_status"})
            return None

    def send_command(self, payload: dict[str, Any], timeout: float = 3.0) -> dict[str, Any] | None:
        with self._lock:
            if self._transport == "disconnected":
                self.ensure_connected()

            if self._transport == "usb":
                resp = self._send_serial_unlocked(payload, timeout=timeout)
                if resp is not None:
                    if resp.get("event") == "status":
                        self._ingest_status_unlocked(resp)
                    elif resp.get("event") == "wifi_result" and resp.get("ip"):
                        self._wifi_host = resp["ip"]
                    return resp
                # USB dropped; try Wi-Fi fallback
                self._close_serial()
                self._transport = "disconnected"
                if not self._try_wifi():
                    return None

            if self._transport == "wifi":
                try:
                    r = self._http.post(
                        f"http://{self._wifi_host}/api/cmd",
                        json=payload,
                        timeout=max(timeout, 2.5),
                    )
                    if r.status_code == 200:
                        resp = r.json()
                        if resp.get("event") == "status":
                            self._ingest_status_unlocked(resp)
                        return resp
                except Exception:
                    self._transport = "disconnected"
            return None

    def _send_serial_unlocked(self, payload: dict[str, Any], timeout: float) -> dict[str, Any] | None:
        if self._ser is None or not self._ser.is_open:
            return None
        try:
            line = (json.dumps(payload, separators=(",", ":")) + "\n").encode("utf-8")
            self._ser.write(line)
            self._ser.flush()

            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                raw = self._ser.readline().decode("utf-8", errors="ignore").strip()
                if not raw:
                    continue
                if not raw.startswith("{"):
                    continue
                try:
                    msg = json.loads(raw)
                except json.JSONDecodeError:
                    continue

                ev = msg.get("event", "")
                # If an async event arrived right before our reply, dispatch it and keep reading
                if ev in ("touch_tap", "touch_double", "touch_hold", "timer_done", "ready"):
                    self._handle_async_msg_unlocked(msg)
                    continue
                return msg
        except Exception:
            return None
        return None

    def _ingest_status_unlocked(self, st: dict[str, Any]) -> None:
        self._last_status = dict(st)
        if st.get("ip"):
            self._wifi_host = st["ip"]
        seq = int(st.get("event_seq") or 0)
        last_ev = st.get("last_event") or ""
        if not self._seq_initialized:
            # Ignore stale events from before this companion session started
            self._last_event_seq = seq
            self._seq_initialized = True
            return
        if seq > self._last_event_seq and last_ev in ("touch_tap", "touch_double", "touch_hold", "timer_done"):
            self._last_event_seq = seq
            if self._on_event:
                self._on_event({"event": last_ev, "seq": seq})
        elif seq > self._last_event_seq:
            self._last_event_seq = seq

    def _handle_async_msg_unlocked(self, msg: dict[str, Any]) -> None:
        seq = int(msg.get("seq") or 0)
        if seq > self._last_event_seq:
            self._last_event_seq = seq
        self._seq_initialized = True
        if self._on_event and msg.get("event") in ("touch_tap", "touch_double", "touch_hold", "timer_done"):
            self._on_event(msg)
