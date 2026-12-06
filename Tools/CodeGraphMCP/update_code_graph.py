#!/usr/bin/env python3
"""Rebuilds the WormsMayhemUE5 code graph snapshot and writes it as JSON.

Called by the Git post-commit hook (see post-commit template in this folder).
Reuses the indexer from worms_graph_mcp.py so snapshot and MCP server stay
in sync. Output lands in the gitignored Intermediate/ tree.
"""

import argparse
import json
import subprocess
import sys
from datetime import datetime, timezone
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from worms_graph_mcp import CodeGraphIndex  # noqa: E402


def git_head(repo: Path) -> str:
    try:
        out = subprocess.run(
            ["git", "rev-parse", "HEAD"],
            cwd=str(repo),
            capture_output=True,
            text=True,
            timeout=10,
        )
        return out.stdout.strip() if out.returncode == 0 else "unknown"
    except (OSError, subprocess.SubprocessError):
        return "unknown"


def main() -> int:
    parser = argparse.ArgumentParser(description="Rebuild WormsMayhemUE5 code graph snapshot")
    parser.add_argument("--repo", default=None, help="Repository root (default: auto-detect)")
    parser.add_argument("--out", default=None, help="Output JSON (default: <repo>/Intermediate/CodeGraph/code_graph.json)")
    parser.add_argument("--quiet", action="store_true", help="Suppress summary output")
    args = parser.parse_args()

    repo = Path(args.repo).resolve() if args.repo else Path(__file__).resolve().parents[2]
    out = Path(args.out).resolve() if args.out else repo / "Intermediate" / "CodeGraph" / "code_graph.json"

    index = CodeGraphIndex(repo)
    index.ensure_fresh()

    snapshot = {
        "repo": str(repo),
        "head": git_head(repo),
        "generatedAt": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "nodeCount": len(index.nodes),
        "edgeCount": len(index.edges),
        "nodes": index.nodes,
        "edges": index.edges,
    }

    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_suffix(".json.tmp")
    tmp.write_text(json.dumps(snapshot, ensure_ascii=False), encoding="utf-8")
    tmp.replace(out)

    if not args.quiet:
        print(f"[code-graph] {snapshot['nodeCount']} nodes, {snapshot['edgeCount']} edges -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())