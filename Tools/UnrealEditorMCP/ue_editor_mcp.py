#!/usr/bin/env python3
import json, socket, struct, sys, time, uuid

MCAST_GROUP = "239.0.0.1"
MCAST_PORT = 6766
PROTO_VER = 1
PROTO_MAGIC = "ue_py"

class UERemoteBridge:
    def __init__(self):
        self.node_id = str(uuid.uuid4())

    def _open_udp(self, timeout: float = 1.0) -> socket.socket:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        sock.settimeout(timeout)
        try:
            sock.bind(("0.0.0.0", MCAST_PORT))
        except OSError:
            sock.bind(("127.0.0.1", 0))
        sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, struct.pack("b", 1))
        sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_LOOP, struct.pack("b", 1))
        try:
            sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_IF, socket.inet_aton("127.0.0.1"))
        except OSError:
            pass
        for iface in ("127.0.0.1", "0.0.0.0"):
            try:
                mreq = socket.inet_aton(MCAST_GROUP) + socket.inet_aton(iface)
                sock.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, mreq)
            except OSError:
                pass
        return sock

    def _send(self, sock: socket.socket, msg_type: str, dest=None, data=None):
        payload = {"version": PROTO_VER, "magic": PROTO_MAGIC, "type": msg_type, "source": self.node_id}
        if dest:
            payload["dest"] = dest
        if data is not None:
            payload["data"] = data
        raw = json.dumps(payload).encode("utf-8")
        for addr in ((MCAST_GROUP, MCAST_PORT), ("127.0.0.1", MCAST_PORT)):
            try:
                sock.sendto(raw, addr)
            except OSError:
                pass

    def discover_nodes(self, timeout: float = 1.2) -> list:
        nodes = {}
        sock = self._open_udp(timeout=0.35)
        try:
            self._send(sock, "ping")
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                try:
                    raw, addr = sock.recvfrom(65536)
                except socket.timeout:
                    continue
                try:
                    msg = json.loads(raw.decode("utf-8", errors="replace"))
                except json.JSONDecodeError:
                    continue
                if msg.get("magic") == PROTO_MAGIC and msg.get("type") == "pong":
                    src = msg.get("source", "")
                    if src and src != self.node_id:
                        nodes[src] = {"node_id": src, "addr": addr[0], "data": msg.get("data") or {}}
                        break
        finally:
            sock.close()
        return list(nodes.values())

    def execute(self, code: str, exec_mode: str = "ExecuteFile", timeout: float = 8.0) -> dict:
        nodes = self.discover_nodes(1.2)
        if not nodes:
            return {"ok": False, "error": "UE 5.8 Editor OFFLINE on 239.0.0.1:6766."}
        target = nodes[0]
        target_id = target["node_id"]
        srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(("127.0.0.1", 0))
        srv.listen(1)
        srv.settimeout(4.0)
        cmd_port = srv.getsockname()[1]
        udp = self._open_udp(timeout=0.5)
        conn = None
        try:
            self._send(udp, "open_connection", dest=target_id, data={"command_ip": "127.0.0.1", "command_port": cmd_port})
            conn, _ = srv.accept()
            conn.settimeout(timeout)
            cmd_msg = {"version": PROTO_VER, "magic": PROTO_MAGIC, "type": "command", "source": self.node_id, "dest": target_id, "data": {"command": code, "unattended": True, "exec_mode": exec_mode}}
            conn.sendall(json.dumps(cmd_msg).encode("utf-8"))
            buf = b""
            while True:
                chunk = conn.recv(65536)
                if not chunk:
                    break
                buf += chunk
                try:
                    resp = json.loads(buf.decode("utf-8", errors="replace"))
                    if resp.get("type") == "command_result":
                        data = resp.get("data") or {}
                        out_lines = []
                        for entry in data.get("output") or []:
                            otype = entry.get("type", "Info")
                            otext = (entry.get("output") or "").rstrip("\r\n")
                            if otext:
                                out_lines.append(f"[{otype}] {otext}" if otype != "Info" else otext)
                        return {"ok": bool(data.get("success", False)), "result": data.get("result", ""), "output": "\n".join(out_lines)}
                except json.JSONDecodeError:
                    continue
            return {"ok": False, "error": "Connection closed before command_result."}
        except socket.timeout:
            return {"ok": False, "error": "Timed out waiting for UE 5.8 TCP handshake."}
        finally:
            if conn is not None:
                try:
                    conn.close()
                except OSError:
                    pass
            try:
                self._send(udp, "close_connection", dest=target_id)
            except OSError:
                pass
            udp.close()
            srv.close()

TOOLS = [
    {"name": "ue_editor_status", "description": "Check if UE 5.8 Editor is online via Python Remote Execution.", "inputSchema": {"type": "object", "properties": {}}},
    {"name": "ue_run_python", "description": "Execute Python code inside live UE 5.8 Editor/PIE.", "inputSchema": {"type": "object", "properties": {"code": {"type": "string"}, "mode": {"type": "string", "default": "ExecuteFile"}}, "required": ["code"]}},
    {"name": "ue_console_cmd", "description": "Execute a UE console command in Editor or PIE.", "inputSchema": {"type": "object", "properties": {"command": {"type": "string"}}, "required": ["command"]}},
]

def send_resp(msg: dict):
    sys.stdout.write(json.dumps(msg, ensure_ascii=False) + "\n")
    sys.stdout.flush()

def main():
    bridge = UERemoteBridge()
    sys.stderr.write("[ue-editor] Ready (239.0.0.1:6766)\n")
    sys.stderr.flush()
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            req = json.loads(line)
        except json.JSONDecodeError:
            continue
        req_id = req.get("id")
        if req_id is None:
            continue
        method = req.get("method", "")
        params = req.get("params") or {}
        if method == "initialize":
            send_resp({"jsonrpc": "2.0", "id": req_id, "result": {"protocolVersion": "2024-11-05", "capabilities": {"tools": {}}, "serverInfo": {"name": "ue-editor", "version": "1.0.0"}}})
        elif method == "ping":
            send_resp({"jsonrpc": "2.0", "id": req_id, "result": {}})
        elif method == "tools/list":
            send_resp({"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS}})
        elif method == "tools/call":
            tname = params.get("name", "")
            args = params.get("arguments") or {}
            try:
                if tname == "ue_editor_status":
                    nodes = bridge.discover_nodes(1.2)
                    text = "UE 5.8 Editor: OFFLINE" if not nodes else "UE 5.8 Editor: ONLINE\n" + json.dumps(nodes, indent=2)
                elif tname == "ue_run_python":
                    res = bridge.execute(str(args.get("code", "")), str(args.get("mode", "ExecuteFile")))
                    if not res.get("ok"):
                        err_msg = res.get("error") or res.get("output") or "Unknown error"
                        text = f"UE Error: {err_msg}"
                    else:
                        parts = []
                        if res.get("output"):
                            parts.append(res["output"])
                        rval = res.get("result")
                        if rval not in (None, "", "None"):
                            parts.append(f"Result: {rval}")
                        text = "\n".join(parts) if parts else "(OK, no stdout)"
                elif tname == "ue_console_cmd":
                    raw_cmd = str(args.get("command", ""))
                    py = "import unreal\nw = unreal.EditorLevelLibrary.get_pie_worlds(True)\nW = w[0] if w else unreal.EditorLevelLibrary.get_editor_world()\nunreal.SystemLibrary.execute_console_command(W, " + json.dumps(raw_cmd) + ")\nprint(" + json.dumps("Executed: " + raw_cmd) + ")"
                    res = bridge.execute(py, "ExecuteFile")
                    text = res.get("output") or res.get("error") or str(res)
                else:
                    text = f"Unknown tool: {tname}"
                send_resp({"jsonrpc": "2.0", "id": req_id, "result": {"content": [{"type": "text", "text": text}]}})
            except Exception as exc:
                send_resp({"jsonrpc": "2.0", "id": req_id, "result": {"isError": True, "content": [{"type": "text", "text": str(exc)}]}})
        else:
            send_resp({"jsonrpc": "2.0", "id": req_id, "error": {"code": -32601, "message": f"Method not found: {method}"}})

if __name__ == "__main__":
    main()
