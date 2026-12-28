#!/usr/bin/env python3
"""
WorkBuddy MCP stdio server for ESP32-S3 LED control.

Zero dependencies except pyserial (MCP JSON-RPC 2.0 over stdio is implemented
directly with the Python standard library, so no framework download is needed).

Two transports share one ASCII line protocol (see firmware main/mcp_led_main.c):
  - serial  (default): USB-UART bridge via pyserial
  - network: WiFi STA + TCP server via stdlib socket

Mode selection (CLI arg > env var > default serial):
  --transport serial|network
  ESP32S3_MCP_TRANSPORT=serial|network
"""

import argparse
import json
import os
import socket
import sys
import threading
import time

import serial

DEFAULT_PROTOCOL = "2024-11-05"
SERVER_INFO = {"name": "esp32s3-led", "version": "1.0.0"}

TRANSPORT = os.environ.get("ESP32S3_MCP_TRANSPORT", "serial").lower()
SERIAL_PORT = os.environ.get("ESP32S3_MCP_PORT", "COM3")
SERIAL_BAUD = int(os.environ.get("ESP32S3_MCP_BAUD", "115200"))
NET_HOST = os.environ.get("ESP32S3_MCP_HOST", "192.168.1.50")
NET_PORT = int(os.environ.get("ESP32S3_MCP_TCP_PORT", "3333"))

VALID_PREFIXES = ("OK ", "ERR ", "PONG", "READY ")

TOOLS = [
    {
        "name": "set_led",
        "description": "打开或关闭 ESP32-S3 板载 WS2812 RGB LED（ON 恢复上次颜色）",
        "inputSchema": {
            "type": "object",
            "properties": {"state": {"type": "string", "enum": ["on", "off"]}},
            "required": ["state"],
        },
    },
    {
        "name": "set_rgb",
        "description": "设置 ESP32-S3 板载 WS2812 RGB LED 的颜色（r/g/b 各 0..255）并点亮",
        "inputSchema": {
            "type": "object",
            "properties": {
                "r": {"type": "integer", "minimum": 0, "maximum": 255},
                "g": {"type": "integer", "minimum": 0, "maximum": 255},
                "b": {"type": "integer", "minimum": 0, "maximum": 255},
            },
            "required": ["r", "g", "b"],
        },
    },
    {
        "name": "toggle_led",
        "description": "翻转 ESP32-S3 板载 WS2812 RGB LED 亮灭状态",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "blink_led",
        "description": "让 LED 闪烁指定次数；闪烁节奏由 ESP32-S3 本地执行，不受 MCP 延迟影响",
        "inputSchema": {
            "type": "object",
            "properties": {
                "times": {"type": "integer", "minimum": 1, "maximum": 100, "default": 3},
                "interval_ms": {"type": "integer", "minimum": 10, "maximum": 5000, "default": 200},
            },
        },
    },
    {
        "name": "get_status",
        "description": "查询 LED 状态、当前传输模式和运行时间",
        "inputSchema": {"type": "object", "properties": {}},
    },
    {
        "name": "ping",
        "description": "检查与 ESP32-S3 开发板的连通性",
        "inputSchema": {"type": "object", "properties": {}},
    },
]


def _is_protocol_line(line: str) -> bool:
    return line.startswith(VALID_PREFIXES)


def _send_serial(cmd: str, timeout: float = 3.0) -> str:
    with serial.Serial(SERIAL_PORT, SERIAL_BAUD, timeout=timeout) as s:
        s.reset_input_buffer()
        s.write((cmd + "\n").encode("ascii"))
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            raw = s.readline()
            if not raw:
                continue
            line = raw.decode("utf-8", "replace").strip()
            if _is_protocol_line(line):
                return line
        raise RuntimeError(f"no response from serial {SERIAL_PORT} for '{cmd}'")


def _send_network(cmd: str, timeout: float = 3.0) -> str:
    with socket.create_connection((NET_HOST, NET_PORT), timeout=timeout) as sock:
        sock.settimeout(timeout)
        sock.sendall((cmd + "\n").encode("ascii"))
        buf = b""
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                chunk = sock.recv(256)
            except socket.timeout:
                break
            if not chunk:
                break
            buf += chunk
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                line = raw.decode("utf-8", "replace").strip()
                if _is_protocol_line(line):
                    return line
        raise RuntimeError(f"no response from tcp {NET_HOST}:{NET_PORT} for '{cmd}'")


def send_command(cmd: str) -> str:
    return _send_network(cmd) if TRANSPORT == "network" else _send_serial(cmd)


def call_tool(name: str, args: dict) -> str:
    if name == "set_led":
        state = str(args.get("state", "")).lower()
        if state not in ("on", "off"):
            return "ERR BAD_ARGS (state must be on/off)"
        return send_command("ON" if state == "on" else "OFF")
    if name == "set_rgb":
        try:
            r, g, b = int(args["r"]), int(args["g"]), int(args["b"])
        except (KeyError, TypeError, ValueError):
            return "ERR BAD_ARGS (r, g, b must be integers 0..255)"
        if not all(0 <= v <= 255 for v in (r, g, b)):
            return "ERR BAD_ARGS (r, g, b must be 0..255)"
        return send_command(f"RGB {r} {g} {b}")
    if name == "toggle_led":
        return send_command("TOGGLE")
    if name == "blink_led":
        times = int(args.get("times", 3))
        interval_ms = int(args.get("interval_ms", 200))
        if not (1 <= times <= 100 and 10 <= interval_ms <= 5000):
            return "ERR BAD_ARGS (times 1..100, interval_ms 10..5000)"
        return send_command(f"BLINK {times} {interval_ms}")
    if name == "get_status":
        return send_command("STATUS")
    if name == "ping":
        return send_command("PING")
    raise ValueError(f"unknown tool: {name}")


def handle_message(msg: dict) -> dict | None:
    """Handle one JSON-RPC 2.0 / MCP message; returns None for notifications."""
    method = msg.get("method")
    rid = msg.get("id")
    params = msg.get("params") or {}

    if method is None:
        return {"jsonrpc": "2.0", "id": rid, "error": {"code": -32600, "message": "Invalid Request"}}

    if method == "initialize":
        return {
            "jsonrpc": "2.0",
            "id": rid,
            "result": {
                "protocolVersion": params.get("protocolVersion", DEFAULT_PROTOCOL),
                "capabilities": {"tools": {}},
                "serverInfo": SERVER_INFO,
            },
        }

    if method.startswith("notifications/"):
        return None

    if method == "ping":
        return {"jsonrpc": "2.0", "id": rid, "result": {}}

    if method == "tools/list":
        return {"jsonrpc": "2.0", "id": rid, "result": {"tools": TOOLS}}

    if method == "tools/call":
        name = params.get("name")
        try:
            text = call_tool(name, params.get("arguments") or {})
            is_error = text.startswith("ERR ")
        except Exception as exc:  # noqa: BLE001
            text = f"ERR {exc}"
            is_error = True
        return {
            "jsonrpc": "2.0",
            "id": rid,
            "result": {"content": [{"type": "text", "text": text}], "isError": is_error},
        }

    return {"jsonrpc": "2.0", "id": rid, "error": {"code": -32601, "message": f"Method not found: {method}"}}


def serve_stdio() -> None:
    for raw in sys.stdin:
        line = raw.strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except json.JSONDecodeError as exc:
            resp = {"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": str(exc)}}
            sys.stdout.write(json.dumps(resp, ensure_ascii=False) + "\n")
            sys.stdout.flush()
            continue
        resp = handle_message(msg)
        if resp is not None:
            sys.stdout.write(json.dumps(resp, ensure_ascii=False) + "\n")
            sys.stdout.flush()


def _mock_response(cmd: str) -> str:
    c = cmd.strip().upper()
    if c == "PING":
        return "PONG"
    if c == "ON":
        return "OK LED=1 RGB=255,255,255"
    if c == "OFF":
        return "OK LED=0"
    if c == "TOGGLE":
        return "OK LED=1 RGB=255,255,255"
    if c.startswith("RGB "):
        parts = c.split()
        if len(parts) != 4 or not all(p.isdigit() and 0 <= int(p) <= 255 for p in parts[1:]):
            return "ERR BAD_ARGS"
        return f"OK LED=1 RGB={parts[1]},{parts[2]},{parts[3]}"
    if c.startswith("BLINK "):
        parts = c.split()
        return f"OK BLINK {parts[1]} {parts[2]}"
    if c == "STATUS":
        return "OK LED=0 RGB=255,255,255 TRANSPORT=mock BLINKING=0 UPTIME=1"
    return "ERR UNKNOWN_CMD"


class _FakeSerial:
    def __init__(self, *args, **kwargs):
        self._buf = b""

    def __enter__(self):
        return self

    def __exit__(self, *args):
        return False

    def reset_input_buffer(self):
        self._buf = b""

    def write(self, data):
        cmd = data.decode("ascii").rstrip("\n")
        self._buf += (_mock_response(cmd) + "\n").encode()
        return len(data)

    def readline(self):
        if b"\n" not in self._buf:
            return b""
        line, self._buf = self._buf.split(b"\n", 1)
        return line + b"\n"


def _check_protocol(label: str) -> None:
    r = handle_message({"jsonrpc": "2.0", "id": 1, "method": "initialize",
                        "params": {"protocolVersion": DEFAULT_PROTOCOL, "capabilities": {},
                                   "clientInfo": {"name": "selftest", "version": "1"}}})
    assert r["result"]["capabilities"] == {"tools": {}}
    assert handle_message({"jsonrpc": "2.0", "method": "notifications/initialized"}) is None
    tools = handle_message({"jsonrpc": "2.0", "id": 2, "method": "tools/list"})["result"]["tools"]
    assert {t["name"] for t in tools} == {"set_led", "set_rgb", "toggle_led", "blink_led", "get_status", "ping"}
    assert call_tool("ping", {}) == "PONG"
    assert call_tool("set_led", {"state": "on"}) == "OK LED=1 RGB=255,255,255"
    assert call_tool("set_led", {"state": "off"}) == "OK LED=0"
    assert call_tool("set_rgb", {"r": 255, "g": 0, "b": 128}) == "OK LED=1 RGB=255,0,128"
    assert "ERR BAD_ARGS" in call_tool("set_rgb", {"r": 300, "g": 0, "b": 0})
    assert call_tool("toggle_led", {}) == "OK LED=1 RGB=255,255,255"
    assert call_tool("blink_led", {"times": 3, "interval_ms": 200}) == "OK BLINK 3 200"
    assert call_tool("get_status", {}).startswith("OK LED=")
    assert "ERR BAD_ARGS" in call_tool("blink_led", {"times": 0, "interval_ms": 200})
    print(f"[selftest] {label} OK: MCP handshake + tools/list + 6 tools", flush=True)


def _selftest_serial() -> None:
    global TRANSPORT
    TRANSPORT = "serial"
    original = serial.Serial
    serial.Serial = _FakeSerial
    try:
        _check_protocol("serial")
    finally:
        serial.Serial = original


def _selftest_network() -> None:
    global TRANSPORT, NET_HOST, NET_PORT
    TRANSPORT = "network"
    srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(("127.0.0.1", 0))
    srv.listen(1)
    NET_HOST, NET_PORT = srv.getsockname()

    stop = threading.Event()

    def handle_conn(conn):
        with conn:
            buf = b""
            while not stop.is_set():
                try:
                    chunk = conn.recv(256)
                except OSError:
                    break
                if not chunk:
                    break
                buf += chunk
                while b"\n" in buf:
                    raw, buf = buf.split(b"\n", 1)
                    conn.sendall((_mock_response(raw.decode()) + "\n").encode())

    def serve():
        srv.settimeout(0.5)
        while not stop.is_set():
            try:
                conn, _ = srv.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            threading.Thread(target=handle_conn, args=(conn,), daemon=True).start()

    t = threading.Thread(target=serve, daemon=True)
    t.start()
    try:
        _check_protocol("network")
    finally:
        stop.set()
        srv.close()


def main() -> None:
    global TRANSPORT, SERIAL_PORT, SERIAL_BAUD, NET_HOST, NET_PORT
    p = argparse.ArgumentParser(description="ESP32-S3 LED MCP stdio server")
    p.add_argument("--transport", choices=["serial", "network"], default=TRANSPORT,
                   help="serial (default) or network")
    p.add_argument("--port", default=SERIAL_PORT, help="serial COM port")
    p.add_argument("--baud", type=int, default=SERIAL_BAUD, help="serial baud rate")
    p.add_argument("--host", default=NET_HOST, help="device IP in network mode")
    p.add_argument("--tcp-port", type=int, default=NET_PORT, help="device TCP port")
    p.add_argument("--selftest", action="store_true",
                   help="verify both transports and MCP protocol with a mock device")
    args = p.parse_args()

    if args.selftest:
        _selftest_serial()
        _selftest_network()
        return

    TRANSPORT = args.transport
    SERIAL_PORT, SERIAL_BAUD = args.port, args.baud
    NET_HOST, NET_PORT = args.host, args.tcp_port
    print(f"[esp32s3-led] transport={TRANSPORT}", file=sys.stderr, flush=True)
    serve_stdio()


if __name__ == "__main__":
    main()
