"""Unified USB Serial + Local Wi-Fi (mDNS / IP) transport with pairing & discovery for Sprout Desk Buddy."""
from __future__ import annotations

import json
import logging
import socket
import threading
import time
from typing import Any, Callable

import requests
import serial
import serial.tools.list_ports
from zeroconf import ServiceBrowser, ServiceListener, Zeroconf

log = logging.getLogger("sprout.transport")
_CLOSE_HEADERS = {"Connection": "close"}
_ASYNC_EVENTS = frozenset({
    "touch_tap", "touch_double", "touch_hold", "timer_done", "ready",
    "paired", "pairing_reset", "visit_start", "visit_end", "visit_arrived",
    "visit_pat", "visit_social",
    "imu_shake", "imu_knock", "imu_tumble", "imu_calibrated",
    "imu_flip_sleep", "imu_flip_wake", "imu_rotate",
})


def _decode_txt_props(raw: dict[bytes, bytes | None] | None) -> dict[str, str]:
    out: dict[str, str] = {}
    if not raw:
        return out
    for k, v in raw.items():
        try:
            ks = k.decode("utf-8", errors="ignore").lower()
            vs = v.decode("utf-8", errors="ignore") if v is not None else ""
            out[ks] = vs
        except Exception:
            continue
    return out


class _MdnsListener(ServiceListener):
    def __init__(
        self,
        on_sprout: Callable[[dict[str, Any]], None],
        on_legacy: Callable[[str, str], None],
        on_remove: Callable[[str, str], None],
    ):
        self._on_sprout = on_sprout
        self._on_legacy = on_legacy
        self._on_remove = on_remove

    def add_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        info = zc.get_service_info(type_, name, timeout=2000)
        if not info or not info.addresses:
            return
        ip = socket.inet_ntoa(info.addresses[0])
        if "_sprout._tcp" in type_:
            props = _decode_txt_props(info.properties)
            dev_id = props.get("id", "").strip().lower()
            if not dev_id:
                return
            self._on_sprout({
                "device_id": dev_id,
                "name": props.get("name") or "Sprout",
                "fw": props.get("fw") or "",
                "theme": props.get("theme") or "classic",
                "character": props.get("char") or "sprout",
                "accessory": props.get("acc") or "none",
                "paired": props.get("paired") == "1",
                "visits_enabled": props.get("visits", "1") != "0",
                "busy": props.get("busy") == "1",
                "busy_reason": "",
                "ip": ip,
                "hostname": f"sprout-{dev_id}.local",
                "legacy": False,
                "transport_seen": "wifi",
                "service_name": name,
                "last_seen": time.monotonic(),
            })
        elif "_http._tcp" in type_:
            if "sprout" in name.lower():
                self._on_legacy(name, ip)

    def update_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        self.add_service(zc, type_, name)

    def remove_service(self, zc: Zeroconf, type_: str, name: str) -> None:
        self._on_remove(type_, name)


class SproutTransport:
    """Connects strictly to the paired Sprout cube over USB Serial or local Wi-Fi."""

    def __init__(self) -> None:
        self._lock = threading.RLock()
        self._ser: serial.Serial | None = None
        self._usb_port: str = ""
        self._wifi_host: str = ""
        self._last_wifi_ip: str = ""
        self._manual_ip: str = ""
        self._paired_device_id: str = ""
        self._pair_token: str = ""
        self._auth_lost: bool = False
        self._wifi_fail_count: int = 0
        self._transport: str = "disconnected"  # "usb" | "wifi" | "disconnected"
        self._last_status: dict[str, Any] = {}
        self._last_event_seq: int = 0
        self._seq_initialized: bool = False
        self._probed_non_sprout_ports: set[str] = set()
        self._last_wifi_usb_scan: float = 0.0
        self._on_event: Callable[[dict[str, Any]], None] | None = None
        self._on_wifi_ip: Callable[[str], None] | None = None
        self._on_auth_lost: Callable[[], None] | None = None
        self._zc: Zeroconf | None = None
        self._browsers: list[ServiceBrowser] = []
        self._http = requests.Session()
        self._discovered_wifi: dict[str, dict[str, Any]] = {}
        self._discovered_legacy: dict[str, str] = {}  # service_name -> ip
        self._discovered_usb: dict[str, dict[str, Any]] = {}  # port -> info

    def start_mdns(self) -> None:
        if self._zc is not None:
            return
        try:
            self._zc = Zeroconf()
            listener = _MdnsListener(
                self._on_sprout_mdns,
                self._on_legacy_mdns,
                self._on_remove_mdns,
            )
            self._browsers = [
                ServiceBrowser(self._zc, "_sprout._tcp.local.", listener),
                ServiceBrowser(self._zc, "_http._tcp.local.", listener),
            ]
        except Exception as exc:
            log.warning("Could not start mDNS browser: %s", exc)
            self._zc = None
            self._browsers = []

    def stop(self) -> None:
        self._close_serial()
        self._browsers = []
        if self._zc is not None:
            try:
                self._zc.close()
            except Exception:
                pass
            self._zc = None

    def set_event_callback(self, cb: Callable[[dict[str, Any]], None]) -> None:
        self._on_event = cb

    def set_on_wifi_ip(self, cb: Callable[[str], None]) -> None:
        self._on_wifi_ip = cb

    def set_on_auth_lost(self, cb: Callable[[], None]) -> None:
        self._on_auth_lost = cb

    def set_pairing(self, device_id: str, token: str) -> None:
        with self._lock:
            new_id = (device_id or "").strip().lower()
            new_tok = (token or "").strip()
            changed = (new_id != self._paired_device_id) or (new_tok != self._pair_token)
            self._paired_device_id = new_id
            self._pair_token = new_tok
            self._auth_lost = False
            if changed:
                self._close_serial()
                self._wifi_host = ""
                self._wifi_fail_count = 0
                self._transport = "disconnected"
                self._last_status = {}
                self._seq_initialized = False
                self._last_event_seq = 0
                self._probed_non_sprout_ports.clear()

    @property
    def is_paired(self) -> bool:
        with self._lock:
            return bool(self._paired_device_id and self._pair_token)

    @property
    def auth_lost(self) -> bool:
        with self._lock:
            return self._auth_lost

    def set_last_wifi_ip(self, ip: str) -> None:
        with self._lock:
            self._last_wifi_ip = (ip or "").strip()

    def set_manual_ip(self, ip: str) -> None:
        with self._lock:
            self._manual_ip = (ip or "").strip()

    def clear_probed_ports(self) -> None:
        with self._lock:
            self._probed_non_sprout_ports.clear()
            self._last_wifi_usb_scan = 0.0

    def _auth_headers(self) -> dict[str, str]:
        h = dict(_CLOSE_HEADERS)
        if self._pair_token:
            h["X-Sprout-Token"] = self._pair_token
        return h

    def mark_discovered_paired(self, device_id: str, paired: bool) -> None:
        did = (device_id or "").strip().lower()
        if not did:
            return
        with self._lock:
            entry = self._discovered_wifi.get(did)
            if entry is not None:
                entry["paired"] = bool(paired)
                entry["last_seen"] = time.monotonic()

    def update_discovered_name(self, device_id: str, name: str) -> None:
        did = (device_id or "").strip().lower()
        clean = (name or "").strip()
        if not did or not clean:
            return
        with self._lock:
            entry = self._discovered_wifi.get(did)
            if entry is not None:
                entry["name"] = clean
                entry["last_seen"] = time.monotonic()

    def refresh_neighbors_info(self) -> tuple[list[dict[str, Any]], bool]:
        """Refresh live /api/info for cached Wi-Fi neighbors so nicknames/themes stay current."""
        with self._lock:
            my_id = self._paired_device_id
            targets = [
                (did, str(info.get("ip") or "").strip(), dict(info))
                for did, info in self._discovered_wifi.items()
                if (not my_id or did != my_id) and info.get("ip")
            ]
        changed = False
        for did, ip, cached in targets:
            fresh = self._fetch_public_info(ip, timeout=(0.6, 1.2))
            if fresh and fresh.get("device_id") == did:
                merged = dict(cached)
                merged.update(fresh)
                merged["last_seen"] = time.monotonic()
                if (
                    merged.get("name") != cached.get("name")
                    or merged.get("theme") != cached.get("theme")
                    or merged.get("character") != cached.get("character")
                    or merged.get("accessory") != cached.get("accessory")
                    or merged.get("busy") != cached.get("busy")
                    or merged.get("busy_reason") != cached.get("busy_reason")
                    or merged.get("visits_enabled") != cached.get("visits_enabled")
                    or merged.get("paired") != cached.get("paired")
                ):
                    changed = True
                with self._lock:
                    if did in self._discovered_wifi:
                        svc = self._discovered_wifi[did].get("service_name")
                        if svc:
                            merged["service_name"] = svc
                    self._discovered_wifi[did] = dict(merged)
        return (self.get_neighbors(), changed)

    def _on_sprout_mdns(self, info: dict[str, Any]) -> None:
        with self._lock:
            dev_id = info["device_id"]
            prev = self._discovered_wifi.get(dev_id)
            self._discovered_wifi[dev_id] = info
            if not prev or prev.get("ip") != info.get("ip"):
                log.info("mDNS _sprout._tcp discovered %s (%s) at %s", info.get("name"), dev_id, info.get("ip"))

    def _on_legacy_mdns(self, name: str, ip: str) -> None:
        with self._lock:
            self._discovered_legacy[name] = ip

    def _on_remove_mdns(self, type_: str, name: str) -> None:
        with self._lock:
            if "_sprout._tcp" in type_:
                stale = [k for k, v in self._discovered_wifi.items() if v.get("service_name") == name]
                for k in stale:
                    self._discovered_wifi.pop(k, None)
            elif "_http._tcp" in type_:
                self._discovered_legacy.pop(name, None)

    @property
    def connection_info(self) -> dict[str, Any]:
        with self._lock:
            mdns_ip = ""
            if self._paired_device_id and self._paired_device_id in self._discovered_wifi:
                mdns_ip = self._discovered_wifi[self._paired_device_id].get("ip", "")
            return {
                "transport": self._transport,
                "usb_port": self._usb_port if self._transport == "usb" else "",
                "wifi_host": self._wifi_host if self._transport == "wifi" else "",
                "mdns_ip": mdns_ip,
                "manual_ip": self._manual_ip,
                "connected": self._transport != "disconnected",
                "paired": bool(self._paired_device_id and self._pair_token),
                "paired_device_id": self._paired_device_id,
                "auth_lost": self._auth_lost,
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

    def _probe_usb_port(self, port: str, timeout: float = 1.4) -> dict[str, Any] | None:
        ser: serial.Serial | None = None
        try:
            ser = serial.Serial()
            ser.port = port
            ser.baudrate = 115200
            ser.timeout = 0.25
            ser.write_timeout = 1.0
            ser.dtr = False
            ser.rts = False
            ser.open()
            time.sleep(0.12)
            ser.reset_input_buffer()
            line = (json.dumps({"cmd": "ping"}, separators=(",", ":")) + "\n").encode("utf-8")
            ser.write(line)
            ser.flush()
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                raw = ser.readline().decode("utf-8", errors="ignore").strip()
                if not raw.startswith("{"):
                    continue
                try:
                    msg = json.loads(raw)
                except json.JSONDecodeError:
                    continue
                if msg.get("event") == "pong":
                    return msg
        except Exception as exc:
            log.debug("USB probe failed on %s: %s", port, exc)
        finally:
            if ser is not None:
                try:
                    ser.close()
                except Exception:
                    pass
        return None

    def scan_devices(self, include_usb: bool = True) -> list[dict[str, Any]]:
        """Return merged list of discovered Wi-Fi, USB, and legacy v1.1.2 Sprout cubes."""
        with self._lock:
            now = time.monotonic()
            # Keep Wi-Fi cache entries that are reasonably fresh
            wifi_entries: dict[str, dict[str, Any]] = {}
            for dev_id, info in list(self._discovered_wifi.items()):
                if now - float(info.get("last_seen") or 0) <= 600.0:
                    wifi_entries[dev_id] = dict(info)
            legacy_ips = sorted(set(self._discovered_legacy.values()))
            manual_ip = self._manual_ip
            active_usb_port = self._usb_port if self._transport == "usb" else ""
            active_status = dict(self._last_status) if self._transport == "usb" else {}

        # Live-refresh /api/info for every cached Wi-Fi cube so pairing/busy state is never stale
        live_verified_ids: set[str] = set()
        for dev_id, cached in list(wifi_entries.items()):
            ip = str(cached.get("ip") or "").strip()
            if not ip:
                continue
            fresh = self._fetch_public_info(ip, timeout=(0.8, 1.5))
            if fresh and fresh.get("device_id") == dev_id:
                merged = dict(cached)
                merged.update(fresh)
                merged["last_seen"] = time.monotonic()
                wifi_entries[dev_id] = merged
                live_verified_ids.add(dev_id)
                with self._lock:
                    if dev_id in self._discovered_wifi:
                        svc = self._discovered_wifi[dev_id].get("service_name")
                        if svc:
                            merged["service_name"] = svc
                    self._discovered_wifi[dev_id] = dict(merged)

        # Also check manual_ip if provided and not yet seen via mDNS
        if manual_ip:
            known_ips = {v.get("ip") for v in wifi_entries.values()}
            if manual_ip not in known_ips:
                probe = self._fetch_public_info(manual_ip)
                if probe:
                    dev_id = probe.get("device_id", "")
                    if dev_id:
                        wifi_entries[dev_id] = probe
                    elif probe.get("legacy") and manual_ip not in legacy_ips:
                        legacy_ips.append(manual_ip)

        # Merge legacy _http._tcp entries whose IP is not already a v1.2.0+ cube
        known_ips = {v.get("ip") for v in wifi_entries.values()}
        results: dict[str, dict[str, Any]] = dict(wifi_entries)
        for lip in legacy_ips:
            if lip in known_ips:
                continue
            info = self._fetch_public_info(lip)
            if info:
                if info.get("legacy"):
                    key = f"legacy:{lip}"
                    results[key] = info
                else:
                    did = info.get("device_id", "")
                    if did:
                        results[did] = info
                        known_ips.add(lip)

        # Optionally probe USB ports (skipping the currently open paired port)
        usb_found: dict[str, dict[str, Any]] = {}
        if include_usb:
            for port in self._candidate_usb_ports():
                if port == active_usb_port and active_status:
                    did = str(active_status.get("device_id") or "").lower()
                    if did:
                        entry = {
                            "device_id": did,
                            "name": active_status.get("name") or "Sprout",
                            "fw": active_status.get("fw") or "",
                            "theme": active_status.get("theme") or "classic",
                            "character": active_status.get("character") or "sprout",
                            "accessory": active_status.get("accessory") or "none",
                            "paired": bool(active_status.get("paired")),
                            "visits_enabled": bool(active_status.get("visits_enabled", True)),
                            "busy": False,
                            "ip": active_status.get("ip") or "",
                            "hostname": active_status.get("hostname") or f"sprout-{did}.local",
                            "legacy": False,
                            "usb_port": port,
                        }
                        usb_found[port] = entry
                        continue
                # Do not interrupt an active serial handle
                with self._lock:
                    if self._ser is not None and self._ser.is_open and self._usb_port == port:
                        continue
                pong = self._probe_usb_port(port)
                if pong:
                    did = str(pong.get("device_id") or "").lower()
                    is_legacy = (not did)
                    entry = {
                        "device_id": did,
                        "name": pong.get("name") or "Sprout",
                        "fw": pong.get("fw") or "",
                        "theme": pong.get("theme") or "classic",
                        "character": pong.get("character") or "sprout",
                        "accessory": pong.get("accessory") or "none",
                        "paired": bool(pong.get("paired", False)),
                        "visits_enabled": bool(pong.get("visits_enabled", True)),
                        "busy": False,
                        "ip": pong.get("ip") or "",
                        "hostname": pong.get("hostname") or (f"sprout-{did}.local" if did else "sprout.local"),
                        "legacy": is_legacy,
                        "usb_port": port,
                    }
                    usb_found[port] = entry

        with self._lock:
            self._discovered_usb = dict(usb_found)
            paired_id = self._paired_device_id

        # Merge USB metadata into Wi-Fi entries (by device_id)
        for port, uinfo in usb_found.items():
            did = uinfo.get("device_id", "")
            if did and did in results:
                results[did]["usb_port"] = port
                if did not in live_verified_ids:
                    results[did]["paired"] = bool(uinfo.get("paired", False))
                    if uinfo.get("name"):
                        results[did]["name"] = uinfo["name"]
                    if uinfo.get("fw"):
                        results[did]["fw"] = uinfo["fw"]
                    results[did]["visits_enabled"] = bool(uinfo.get("visits_enabled", True))
                    with self._lock:
                        if did in self._discovered_wifi:
                            self._discovered_wifi[did]["paired"] = bool(uinfo.get("paired", False))
            elif uinfo.get("legacy"):
                results[f"legacy-usb:{port}"] = uinfo
            elif did:
                results[did] = uinfo

        final_list: list[dict[str, Any]] = []
        for item in results.values():
            rec = dict(item)
            rec["is_paired_to_me"] = bool(paired_id and rec.get("device_id") == paired_id)
            rec.setdefault("usb_port", "")
            rec.setdefault("ip", "")
            rec.setdefault("legacy", False)
            final_list.append(rec)

        final_list.sort(key=lambda x: (
            not x.get("is_paired_to_me"),
            bool(x.get("legacy")),
            str(x.get("name") or "").lower(),
            str(x.get("device_id") or ""),
        ))
        return final_list

    def get_neighbors(self) -> list[dict[str, Any]]:
        """Return discovered v1.2.0+ Sprout cubes excluding the cube paired to this PC."""
        with self._lock:
            my_id = self._paired_device_id
            items = []
            for dev_id, info in self._discovered_wifi.items():
                if my_id and dev_id == my_id:
                    continue
                items.append(dict(info))
        items.sort(key=lambda x: (str(x.get("name") or "").lower(), str(x.get("device_id") or "")))
        return items

    def _fetch_public_info(self, host: str, timeout: tuple[float, float] = (1.5, 2.5)) -> dict[str, Any] | None:
        try:
            r = self._http.get(
                f"http://{host}/api/info",
                headers=_CLOSE_HEADERS,
                timeout=timeout,
            )
            if r.status_code == 200:
                data = r.json()
                did = str(data.get("device_id") or "").lower()
                if did:
                    return {
                        "device_id": did,
                        "name": data.get("name") or "Sprout",
                        "fw": data.get("fw") or "",
                        "theme": data.get("theme") or "classic",
                        "character": data.get("character") or "sprout",
                        "accessory": data.get("accessory") or "none",
                        "paired": bool(data.get("paired", False)),
                        "visits_enabled": bool(data.get("visits_enabled", True)),
                        "busy": bool(data.get("busy", False)),
                        "busy_reason": str(data.get("busy_reason") or ""),
                        "ip": data.get("ip") or host,
                        "hostname": data.get("hostname") or f"sprout-{did}.local",
                        "legacy": False,
                        "transport_seen": "wifi",
                    }
        except Exception:
            pass

        # Fallback: detect legacy v1.1.2 cube whose /api/status is unauthenticated
        try:
            r = self._http.get(
                f"http://{host}/api/status",
                headers=_CLOSE_HEADERS,
                timeout=timeout,
            )
            if r.status_code == 200:
                data = r.json()
                if data.get("event") == "status" and not data.get("device_id"):
                    return {
                        "device_id": "",
                        "name": data.get("name") or "Sprout (Legacy)",
                        "fw": data.get("fw") or "1.1.x",
                        "theme": data.get("theme") or "classic",
                        "character": data.get("character") or "sprout",
                        "accessory": data.get("accessory") or "none",
                        "paired": False,
                        "visits_enabled": False,
                        "busy": False,
                        "busy_reason": "",
                        "ip": data.get("ip") or host,
                        "hostname": data.get("hostname") or "sprout.local",
                        "legacy": True,
                        "transport_seen": "wifi",
                    }
        except Exception:
            pass
        return None

    def _pair_http(self, host: str, path: str, payload: dict[str, Any]) -> dict[str, Any]:
        try:
            r = self._http.post(
                f"http://{host}{path}",
                json=payload,
                headers=_CLOSE_HEADERS,
                timeout=(2.0, 5.0),
            )
            try:
                data = r.json()
            except Exception:
                data = {"ok": False, "error": f"HTTP {r.status_code}"}
            data.setdefault("http_status", r.status_code)
            return data
        except Exception as exc:
            return {"ok": False, "error": f"Could not reach cube ({host}): {exc}"}

    def _pair_usb(self, port: str, payload: dict[str, Any], timeout: float = 3.0) -> dict[str, Any]:
        ser: serial.Serial | None = None
        try:
            ser = serial.Serial()
            ser.port = port
            ser.baudrate = 115200
            ser.timeout = 0.25
            ser.write_timeout = 1.0
            ser.dtr = False
            ser.rts = False
            ser.open()
            time.sleep(0.12)
            ser.reset_input_buffer()
            line = (json.dumps(payload, separators=(",", ":")) + "\n").encode("utf-8")
            ser.write(line)
            ser.flush()
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                raw = ser.readline().decode("utf-8", errors="ignore").strip()
                if not raw.startswith("{"):
                    continue
                try:
                    msg = json.loads(raw)
                except json.JSONDecodeError:
                    continue
                if msg.get("event") in _ASYNC_EVENTS and "ok" not in msg and "token" not in msg:
                    continue
                return msg
            return {"ok": False, "error": f"Timed out waiting for cube on {port}"}
        except Exception as exc:
            return {"ok": False, "error": f"USB error on {port}: {exc}"}
        finally:
            if ser is not None:
                try:
                    ser.close()
                except Exception:
                    pass

    def pair_start(self, ip: str, usb_port: str, host_label: str) -> dict[str, Any]:
        if ip:
            return self._pair_http(ip, "/api/pair/start", {"host": host_label})
        if usb_port:
            with self._lock:
                if self._usb_port == usb_port:
                    self._close_serial()
                    self._transport = "disconnected"
            return self._pair_usb(usb_port, {"cmd": "pair_start", "host": host_label})
        return {"ok": False, "error": "No IP or USB port specified for pairing."}

    def pair_confirm(self, ip: str, usb_port: str, pin: str, host_label: str) -> dict[str, Any]:
        if ip:
            return self._pair_http(ip, "/api/pair/confirm", {"pin": pin, "host": host_label})
        if usb_port:
            with self._lock:
                if self._usb_port == usb_port:
                    self._close_serial()
                    self._transport = "disconnected"
            return self._pair_usb(usb_port, {"cmd": "pair_confirm", "pin": pin, "host": host_label})
        return {"ok": False, "error": "No IP or USB port specified for pairing."}

    def pair_cancel(self, ip: str, usb_port: str) -> dict[str, Any]:
        if ip:
            return self._pair_http(ip, "/api/pair/cancel", {})
        if usb_port:
            return self._pair_usb(usb_port, {"cmd": "pair_cancel"})
        return {"ok": True}

    def usb_reset_pairing(self, usb_port: str) -> dict[str, Any]:
        if not usb_port:
            return {"ok": False, "error": "Select a USB port first."}
        with self._lock:
            if self._usb_port == usb_port:
                self._close_serial()
                self._transport = "disconnected"
        return self._pair_usb(usb_port, {"cmd": "usb_reset_pairing"})

    def _try_open_usb(self, only_unprobed: bool = False) -> bool:
        if not self._paired_device_id or not self._pair_token:
            return False

        # Check if already open and alive and still matches our paired ID
        if self._ser is not None and self._ser.is_open:
            resp = self._send_serial_unlocked({"cmd": "ping"}, timeout=1.2)
            if resp and resp.get("event") == "pong" and str(resp.get("device_id") or "").lower() == self._paired_device_id:
                self._transport = "usb"
                return True
            self._close_serial()

        cand_list = self._candidate_usb_ports()
        cand_set = set(cand_list)
        self._probed_non_sprout_ports &= cand_set
        ports_to_try = [p for p in cand_list if (not only_unprobed or p not in self._probed_non_sprout_ports)]

        for port in ports_to_try:
            try:
                ser = serial.Serial()
                ser.port = port
                ser.baudrate = 115200
                ser.timeout = 0.25
                ser.write_timeout = 1.0
                ser.dtr = False
                ser.rts = False
                ser.open()
                time.sleep(0.12)
                ser.reset_input_buffer()
                self._ser = ser
                self._usb_port = port
                resp = self._send_serial_unlocked({"cmd": "ping"}, timeout=1.5)
                if resp and resp.get("event") == "pong":
                    did = str(resp.get("device_id") or "").lower()
                    if did == self._paired_device_id:
                        self._transport = "usb"
                        self._auth_lost = False
                        self._probed_non_sprout_ports.discard(port)
                        log.info("Connected over USB %s (id=%s)", port, did)
                        return True
                    # Different cube plugged in; never auto-grab it
                    log.info("Ignoring unrelated USB cube %s on %s (paired=%s)", did or "legacy", port, self._paired_device_id)
                self._close_serial()
                self._probed_non_sprout_ports.add(port)
            except Exception as exc:
                self._close_serial()
                self._probed_non_sprout_ports.add(port)
                log.debug("Could not probe USB port %s: %s", port, exc)
        return False

    def _wifi_candidates(self) -> list[str]:
        if not self._paired_device_id:
            return []
        mdns_ip = ""
        info = self._discovered_wifi.get(self._paired_device_id)
        if info:
            mdns_ip = str(info.get("ip") or "")
        cands: list[str] = []
        for h in [
            self._wifi_host,
            mdns_ip,
            self._manual_ip,
            self._last_wifi_ip,
            f"sprout-{self._paired_device_id}.local",
        ]:
            h = (h or "").strip()
            if h and h not in cands:
                cands.append(h)
        return cands

    def _handle_unauthorized_wifi(self, host: str) -> None:
        info = self._fetch_public_info(host)
        if info and info.get("device_id") == self._paired_device_id and not info.get("paired", True):
            log.warning("Paired cube %s reports unpaired state (physical reset). Marking auth_lost.", self._paired_device_id)
            self._auth_lost = True
            self._transport = "disconnected"
            if self._on_auth_lost:
                try:
                    self._on_auth_lost()
                except Exception:
                    pass

    def _try_wifi(self) -> bool:
        if not self._paired_device_id or not self._pair_token:
            return False
        for host in self._wifi_candidates():
            try:
                t0 = time.monotonic()
                r = self._http.get(
                    f"http://{host}/api/status",
                    headers=self._auth_headers(),
                    timeout=(1.5, 3.0),
                )
                ms = (time.monotonic() - t0) * 1000.0
                if r.status_code == 401:
                    self._handle_unauthorized_wifi(host)
                    continue
                if r.status_code == 200:
                    data = r.json()
                    if data.get("event") == "status":
                        did = str(data.get("device_id") or "").lower()
                        if did != self._paired_device_id:
                            log.debug("Skipping Wi-Fi host %s: device_id=%s != paired=%s", host, did, self._paired_device_id)
                            continue
                        ip = data.get("ip") or host
                        self._wifi_host = ip
                        self._last_wifi_ip = ip
                        self._wifi_fail_count = 0
                        self._auth_lost = False
                        self._transport = "wifi"
                        self._ingest_status_unlocked(data)
                        log.info(
                            "Connected over Wi-Fi %s id=%s (%.0fms, rssi=%s, heap=%s, fw=%s)",
                            ip, did, ms, data.get("wifi_rssi"), data.get("free_heap"), data.get("fw"),
                        )
                        if self._on_wifi_ip and data.get("ip"):
                            try:
                                self._on_wifi_ip(data["ip"])
                            except Exception:
                                pass
                        return True
            except Exception as exc:
                log.debug("Wi-Fi probe %s failed: %s: %s", host, type(exc).__name__, exc)
                continue
        return False

    def ensure_connected(self) -> str:
        """Connect strictly to the paired cube. Never grabs an unpaired/foreign cube."""
        with self._lock:
            if not self._paired_device_id or not self._pair_token:
                self._transport = "disconnected"
                return "disconnected"

            if self._transport == "usb":
                if self._ser and self._ser.is_open:
                    return "usb"
                self._transport = "disconnected"

            has_known_wifi = any([
                self._wifi_host,
                self._paired_device_id in self._discovered_wifi,
                self._manual_ip,
                self._last_wifi_ip,
            ])
            if has_known_wifi and self._try_wifi():
                return "wifi"

            if self._try_open_usb(only_unprobed=True):
                return "usb"

            if not has_known_wifi and self._try_wifi():
                return "wifi"

            self._transport = "disconnected"
            return "disconnected"

    def poll_events_and_status(self) -> dict[str, Any] | None:
        with self._lock:
            if not self._paired_device_id or not self._pair_token:
                self._transport = "disconnected"
                return None

            if self._transport == "usb":
                if self._ser is None or not self._ser.is_open:
                    self._transport = "disconnected"
                    return None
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
                if st and st.get("code") in ("unpaired", "unauthorized"):
                    self._auth_lost = True
                    self._close_serial()
                    self._transport = "disconnected"
                    if self._on_auth_lost:
                        try:
                            self._on_auth_lost()
                        except Exception:
                            pass
                    return None
                self._close_serial()
                self._transport = "disconnected"
                return None

            if self._transport == "wifi":
                now_mono = time.monotonic()
                if now_mono - self._last_wifi_usb_scan >= 10.0:
                    self._last_wifi_usb_scan = now_mono
                    cand_ports = set(self._candidate_usb_ports())
                    self._probed_non_sprout_ports &= cand_ports
                    unprobed = cand_ports - self._probed_non_sprout_ports
                    if unprobed and self._try_open_usb(only_unprobed=True):
                        st = self._send_serial_unlocked({"cmd": "get_status"}, timeout=1.4)
                        if st and st.get("event") == "status":
                            self._ingest_status_unlocked(st)
                            return st
                try:
                    t0 = time.monotonic()
                    r = self._http.get(
                        f"http://{self._wifi_host}/api/status",
                        headers=self._auth_headers(),
                        timeout=(2.0, 3.5),
                    )
                    ms = (time.monotonic() - t0) * 1000.0
                    if r.status_code == 401:
                        self._handle_unauthorized_wifi(self._wifi_host)
                        self._transport = "disconnected"
                        return None
                    if r.status_code == 200:
                        st = r.json()
                        self._wifi_fail_count = 0
                        if ms > 1200.0:
                            log.warning("Slow Wi-Fi poll %s: %.0fms (rssi=%s)", self._wifi_host, ms, st.get("wifi_rssi"))
                        self._ingest_status_unlocked(st)
                        return st
                    raise RuntimeError(f"HTTP {r.status_code}")
                except Exception as exc:
                    self._wifi_fail_count += 1
                    log.warning(
                        "Wi-Fi poll %s failed (%d/3): %s: %s",
                        self._wifi_host, self._wifi_fail_count, type(exc).__name__, exc,
                    )
                    if self._wifi_fail_count >= 3:
                        log.warning("Marking Wi-Fi disconnected after %d consecutive failures", self._wifi_fail_count)
                        self._transport = "disconnected"
                return None

            if self.ensure_connected() != "disconnected":
                return self.send_command({"cmd": "get_status"})
            return None

    def send_command(self, payload: dict[str, Any], timeout: float = 3.0) -> dict[str, Any] | None:
        with self._lock:
            if not self._paired_device_id or not self._pair_token:
                return None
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
                self._close_serial()
                self._transport = "disconnected"
                if not self._try_wifi():
                    return None

            if self._transport == "wifi":
                cmd_timeout = max(timeout, 4.0)
                for attempt in range(2):
                    try:
                        r = self._http.post(
                            f"http://{self._wifi_host}/api/cmd",
                            json=payload,
                            headers=self._auth_headers(),
                            timeout=(2.0, cmd_timeout),
                        )
                        if r.status_code == 401:
                            self._handle_unauthorized_wifi(self._wifi_host)
                            self._transport = "disconnected"
                            return None
                        if r.status_code == 200:
                            resp = r.json()
                            self._wifi_fail_count = 0
                            if resp.get("event") == "status":
                                self._ingest_status_unlocked(resp)
                            return resp
                        if r.status_code in (400, 403, 409, 429):
                            try:
                                return r.json()
                            except Exception:
                                return {"ok": False, "error": f"HTTP {r.status_code}"}
                        raise RuntimeError(f"HTTP {r.status_code}")
                    except Exception as exc:
                        log.warning(
                            "Wi-Fi cmd %s to %s failed (attempt %d/2): %s: %s",
                            payload.get("cmd"), self._wifi_host, attempt + 1, type(exc).__name__, exc,
                        )
                        if attempt == 0:
                            time.sleep(0.15)
                            continue
                        self._wifi_fail_count += 1
                        if self._wifi_fail_count >= 3:
                            log.warning("Marking Wi-Fi disconnected after command failures")
                            self._transport = "disconnected"
            return None

    def _send_serial_unlocked(self, payload: dict[str, Any], timeout: float) -> dict[str, Any] | None:
        if self._ser is None or not self._ser.is_open:
            return None
        try:
            body = dict(payload)
            cmd_name = body.get("cmd", "")
            if self._pair_token and cmd_name not in ("ping", "get_info", "pair_start", "pair_confirm", "pair_cancel", "usb_reset_pairing"):
                body["token"] = self._pair_token
            line = (json.dumps(body, separators=(",", ":")) + "\n").encode("utf-8")
            self._ser.write(line)
            self._ser.flush()

            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                raw = self._ser.readline().decode("utf-8", errors="ignore").strip()
                if not raw or not raw.startswith("{"):
                    continue
                try:
                    msg = json.loads(raw)
                except json.JSONDecodeError:
                    continue

                ev = msg.get("event", "")
                if ev in _ASYNC_EVENTS and "ok" not in msg and "token" not in msg:
                    self._handle_async_msg_unlocked(msg)
                    continue
                return msg
        except Exception:
            return None
        return None

    def _ingest_status_unlocked(self, st: dict[str, Any]) -> None:
        self._last_status = dict(st)
        ip = (st.get("ip") or "").strip()
        if ip:
            changed = (ip != self._last_wifi_ip)
            self._wifi_host = ip
            self._last_wifi_ip = ip
            if changed and self._on_wifi_ip:
                try:
                    self._on_wifi_ip(ip)
                except Exception:
                    pass
        seq = int(st.get("event_seq") or 0)
        last_ev = st.get("last_event") or ""
        if not self._seq_initialized:
            self._last_event_seq = seq
            self._seq_initialized = True
            return
        if seq > self._last_event_seq and last_ev in ("touch_tap", "touch_double", "touch_hold", "timer_done", "visit_start", "visit_end", "visit_arrived", "visit_pat", "visit_social"):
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
        if self._on_event and msg.get("event") in ("touch_tap", "touch_double", "touch_hold", "timer_done", "visit_start", "visit_end", "visit_arrived", "visit_pat", "visit_social"):
            self._on_event(msg)
