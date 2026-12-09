#!/usr/bin/env python3
"""
Zero-VRAM DuckDuckGo Search & Page Reader MCP server (JSON-RPC stdio)
for Qwen Code CLI. Caps output length to protect local context budgets.
"""

import html
import json
import re
import sys
import urllib.request

try:
    from ddgs import DDGS
except ImportError:
    from duckduckgo_search import DDGS


def run_ddg_search(query: str, max_results: int = 5, region: str = "wt-wt") -> str:
    q = query.strip()
    if not q:
        return "Error: empty search query."
    limit = max(1, min(10, int(max_results)))

    with DDGS() as ddgs:
        results = list(ddgs.text(q, region=region, safesearch="moderate", max_results=limit))

    if not results:
        return f"No DuckDuckGo results found for: {q}"

    lines = [f"### DuckDuckGo Search Results for `{q}` ({len(results)} hits)"]
    for idx, item in enumerate(results, start=1):
        title = (item.get("title") or "Untitled").strip()
        href = (item.get("href") or item.get("link") or "").strip()
        body = re.sub(r"\s+", " ", (item.get("body") or item.get("snippet") or "")).strip()
        if len(body) > 350:
            body = body[:347] + "..."
        lines.append(f"\n{idx}. **{title}**\n   - URL: {href}\n   - Snippet: {body}")
    return "\n".join(lines)


def read_webpage_text(url: str, max_chars: int = 6000) -> str:
    target = url.strip()
    if not target.startswith(("http://", "https://")):
        return "Error: URL must start with http:// or https://"
    cap = max(500, min(15000, int(max_chars)))

    req = urllib.request.Request(
        target,
        headers={"User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) QwenCodeMCP/1.0"}
    )
    with urllib.request.urlopen(req, timeout=15) as resp:
        raw_html = resp.read().decode("utf-8", errors="replace")

    cleaned = re.sub(r"<(script|style|nav|footer|header)[^>]*>.*?</\1>", " ", raw_html, flags=re.DOTALL | re.IGNORECASE)
    cleaned = re.sub(r"<[^>]+>", " ", cleaned)
    cleaned = html.unescape(cleaned)
    cleaned = re.sub(r"\s+", " ", cleaned).strip()

    if len(cleaned) > cap:
        cleaned = cleaned[:cap] + "\n...[truncated to preserve context window]"
    return f"### Content from {target}\n\n{cleaned}"


TOOLS_SCHEMA = [
    {
        "name": "ddg_search",
        "description": (
            "Search the web via DuckDuckGo without an API key. Returns compact titles, URLs, "
            "and snippets. Use this for Unreal Engine 5.8 docs, C++ API lookups, or error messages."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "query": {
                    "type": "string",
                    "description": "Search query keywords."
                },
                "max_results": {
                    "type": "integer",
                    "description": "Number of results to return (1-10, default 5).",
                    "default": 5
                }
            },
            "required": ["query"]
        }
    },
    {
        "name": "ddg_read_url",
        "description": (
            "Fetch and extract plain readable text from a specific URL returned by ddg_search, "
            "automatically truncated to protect the local context window."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "url": {
                    "type": "string",
                    "description": "Full http:// or https:// URL to read."
                },
                "max_chars": {
                    "type": "integer",
                    "description": "Maximum characters to return (500-15000, default 6000).",
                    "default": 6000
                }
            },
            "required": ["url"]
        }
    }
]


def send_response(msg: dict):
    sys.stdout.write(json.dumps(msg, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def main():
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            req = json.loads(line)
        except json.JSONDecodeError:
            continue

        req_id = req.get("id")
        method = req.get("method", "")
        params = req.get("params") or {}

        if req_id is None:
            continue

        if method == "initialize":
            send_response({
                "jsonrpc": "2.0",
                "id": req_id,
                "result": {
                    "protocolVersion": "2024-11-05",
                    "capabilities": {"tools": {}},
                    "serverInfo": {"name": "duckduckgo-search", "version": "1.0.0"}
                }
            })
        elif method == "ping":
            send_response({"jsonrpc": "2.0", "id": req_id, "result": {}})
        elif method == "tools/list":
            send_response({"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS_SCHEMA}})
        elif method == "tools/call":
            tool_name = params.get("name", "")
            args = params.get("arguments") or {}
            try:
                if tool_name == "ddg_search":
                    text = run_ddg_search(
                        query=str(args.get("query", "")),
                        max_results=int(args.get("max_results", 5))
                    )
                elif tool_name == "ddg_read_url":
                    text = read_webpage_text(
                        url=str(args.get("url", "")),
                        max_chars=int(args.get("max_chars", 6000))
                    )
                else:
                    text = f"Unknown tool: {tool_name}"
                send_response({
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "result": {"content": [{"type": "text", "text": text}]}
                })
            except Exception as exc:
                send_response({
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "result": {
                        "isError": True,
                        "content": [{"type": "text", "text": f"DuckDuckGo MCP error: {exc}"}]
                    }
                })
        else:
            send_response({
                "jsonrpc": "2.0",
                "id": req_id,
                "error": {"code": -32601, "message": f"Method not found: {method}"}
            })


if __name__ == "__main__":
    main()