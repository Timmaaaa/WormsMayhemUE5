#!/usr/bin/env python3
"""
Zero-VRAM, zero-dependency MCP stdio server for WormsMayhemUE5.
Indexes C++ classes/structs/interfaces, UE5 macros, Build.cs dependencies,
FInstancedStruct payload links, .cpp cross-references, and mod.json hooks.
"""

import json
import os
import re
import sys
from collections import deque
from pathlib import Path

SKIP_DIRS = {
    ".git", ".vs", ".vscode", ".qwen", "Binaries", "Intermediate",
    "DerivedDataCache", "Saved", "Content", "Tools"
}

UE_TYPE_MACROS = {"UCLASS", "USTRUCT", "UINTERFACE", "UENUM"}

# Regex patterns for UE5 C++ and project files
RE_UE_MACRO = re.compile(r"\b(UCLASS|USTRUCT|UINTERFACE|UENUM)\s*\(([^)]*)\)")
RE_TYPE_DECL = re.compile(
    r"\b(class|struct|enum\s+class)\s+(?:[A-Z0-9_]+_API\s+)?([A-Za-z_][A-Za-z0-9_]*)\s*(?::\s*([^{;]+))?\s*\{"
)
RE_UPROPERTY = re.compile(
    r"UPROPERTY\s*\(([^)]*)\)\s*([^;\{]+?)\s+([A-Za-z_][A-Za-z0-9_]*)\s*(?:=[^;]+)?;"
)
RE_UFUNCTION = re.compile(
    r"UFUNCTION\s*\(([^)]*)\)\s*([^\(\);]+?\s+[A-Za-z_][A-Za-z0-9_]*\s*\([^\)]*\)\s*(?:const)?)\s*;"
)
RE_DELEGATE = re.compile(
    r"(DECLARE_(?:DYNAMIC_)?(?:MULTICAST_)?DELEGATE[A-Za-z0-9_]*)\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)"
)
RE_INCLUDE = re.compile(r'#include\s+"([^"]+)"')
RE_IDENT = re.compile(r"\b([AUFIE][A-Z][A-Za-z0-9_]{2,})\b")
RE_BUILD_DEPS = re.compile(
    r"(?:Public|Private|DynamicallyLoaded)DependencyModuleNames\.AddRange\s*\(\s*new\s+string\[\]\s*\{([^}]+)\}",
    re.DOTALL,
)


def strip_comments(text: str) -> str:
    text = re.sub(r"//.*", "", text)
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    return text


def find_matching_brace(text: str, open_idx: int) -> int:
    depth = 0
    i = open_idx
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return n - 1


def infer_module(rel_path: str) -> str:
    parts = rel_path.replace("\\", "/").split("/")
    if len(parts) >= 2 and parts[0] == "Source":
        return parts[1]
    if len(parts) >= 4 and parts[0] == "Plugins" and parts[2] == "Source":
        return parts[3]
    if len(parts) >= 2 and parts[0] == "Plugins":
        return parts[1]
    if len(parts) >= 2 and parts[0] == "Mods":
        return f"Mod:{parts[1]}"
    return "Root"


class CodeGraphIndex:
    def __init__(self, root: Path):
        self.root = root.resolve()
        self.nodes: dict[str, dict] = {}
        self.edges: list[dict] = []
        self.file_to_symbols: dict[str, list[str]] = {}
        self._last_sig: tuple[int, float] = (-1, -1.0)

    def _collect_files(self) -> list[Path]:
        files: list[Path] = []
        for dirpath, dirnames, filenames in os.walk(self.root):
            dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS]
            for fn in filenames:
                p = Path(dirpath) / fn
                suf = p.suffix.lower()
                if suf in {".h", ".cpp", ".cs", ".uplugin", ".uproject"} or fn.lower() == "mod.json":
                    files.append(p)
        return files

    def ensure_fresh(self) -> bool:
        files = self._collect_files()
        max_mtime = 0.0
        for f in files:
            try:
                mt = f.stat().st_mtime
                if mt > max_mtime:
                    max_mtime = mt
            except OSError:
                pass
        sig = (len(files), max_mtime)
        if sig == self._last_sig and self.nodes:
            return False
        self.build(files)
        self._last_sig = sig
        return True

    def _add_node(self, node_id: str, **kwargs):
        if node_id not in self.nodes:
            self.nodes[node_id] = {
                "id": node_id,
                "kind": kwargs.get("kind", "symbol"),
                "module": kwargs.get("module", "Unknown"),
                "file": kwargs.get("file", ""),
                "line": kwargs.get("line", 0),
                "ue_macro": kwargs.get("ue_macro", ""),
                "specifiers": kwargs.get("specifiers", ""),
                "bases": kwargs.get("bases", []),
                "properties": kwargs.get("properties", []),
                "functions": kwargs.get("functions", []),
                "delegates": kwargs.get("delegates", []),
                "notes": kwargs.get("notes", []),
            }
        else:
            existing = self.nodes[node_id]
            for k, v in kwargs.items():
                if v and not existing.get(k):
                    existing[k] = v

    def _add_edge(self, src: str, dst: str, rel: str, context: str = ""):
        if src == dst:
            return
        self.edges.append({"src": src, "dst": dst, "rel": rel, "context": context})

    def build(self, files: list[Path]):
        self.nodes.clear()
        self.edges.clear()
        self.file_to_symbols.clear()

        cpp_files: list[tuple[str, str]] = []
        header_includes: list[tuple[str, str]] = []
        mod_files: list[tuple[str, str]] = []

        for path in files:
            rel = path.relative_to(self.root).as_posix()
            mod = infer_module(rel)
            try:
                raw = path.read_text(encoding="utf-8-sig", errors="replace")
            except OSError:
                continue

            fn_lower = path.name.lower()
            if fn_lower.endswith(".build.cs"):
                mod_name = path.name[:-9]
                self._add_node(mod_name, kind="Module", module=mod_name, file=rel)
                for m in RE_BUILD_DEPS.finditer(raw):
                    deps = re.findall(r'"([^"]+)"', m.group(1))
                    for dep in deps:
                        self._add_node(dep, kind="ExternalModule" if dep not in self.nodes else self.nodes[dep]["kind"])
                        self._add_edge(mod_name, dep, "MODULE_DEPENDS_ON", rel)
            elif fn_lower.endswith(".uplugin") or fn_lower.endswith(".uproject"):
                self._parse_plugin_or_project(rel, raw)
            elif fn_lower == "mod.json":
                mod_files.append((rel, raw))
            elif fn_lower.endswith(".h"):
                self._parse_header(rel, mod, raw, header_includes)
            elif fn_lower.endswith(".cpp"):
                cpp_files.append((rel, raw))

        known_symbols = set(self.nodes.keys())

        # Resolve header include edges
        header_stem_to_syms: dict[str, list[str]] = {}
        for fpath, syms in self.file_to_symbols.items():
            header_stem_to_syms[Path(fpath).name] = syms

        for src_file, inc_target in header_includes:
            inc_name = Path(inc_target).name
            src_syms = self.file_to_symbols.get(src_file, [])
            dst_syms = header_stem_to_syms.get(inc_name, [])
            for s in src_syms:
                for d in dst_syms:
                    self._add_edge(s, d, "INCLUDES_HEADER", src_file)

        # Resolve cross-references in .cpp files (e.g., FInstancedStruct payloads, Cast<T>, GetSubsystem<T>)
        for rel, raw in cpp_files:
            clean = strip_comments(raw)
            stem = Path(rel).stem
            owner_syms = [
                s for s, n in self.nodes.items()
                if Path(n["file"]).stem == stem and n["kind"] in {"UCLASS", "USTRUCT", "UINTERFACE", "class", "struct"}
            ]
            if not owner_syms:
                owner_syms = [infer_module(rel)]

            found_ids = set(RE_IDENT.findall(clean)) & known_symbols
            for owner in owner_syms:
                for target in found_ids:
                    if target != owner and self.nodes[target]["kind"] not in {"Module", "ExternalModule"}:
                        self._add_edge(owner, target, "REFERENCES_IN_CPP", rel)

        # Resolve mod.json hooks
        for rel, raw in mod_files:
            self._parse_mod_json(rel, raw, known_symbols)

        # Deduplicate edges
        seen_edges = set()
        unique_edges = []
        for e in self.edges:
            key = (e["src"], e["dst"], e["rel"])
            if key not in seen_edges:
                seen_edges.add(key)
                unique_edges.append(e)
        self.edges = unique_edges

    def _parse_plugin_or_project(self, rel: str, raw: str):
        try:
            data = json.loads(raw)
        except json.JSONDecodeError:
            return
        for mod in data.get("Modules", []):
            mname = mod.get("Name", "")
            if mname:
                phase = mod.get("LoadingPhase", "Default")
                mtype = mod.get("Type", "Runtime")
                self._add_node(mname, kind="Module", module=mname, file=rel, notes=[f"Type={mtype}, LoadingPhase={phase}"])
        for plug in data.get("Plugins", []):
            pname = plug.get("Name", "")
            if pname and plug.get("Enabled", False):
                self._add_node(pname, kind="Plugin", file=rel)

    def _parse_mod_json(self, rel: str, raw: str, known_symbols: set[str]):
        try:
            data = json.loads(raw)
        except json.JSONDecodeError:
            return
        mod_id = data.get("modId") or data.get("id") or Path(rel).parent.name
        node_id = f"ModManifest:{mod_id}"
        self._add_node(
            node_id,
            kind="ModManifest",
            module=infer_module(rel),
            file=rel,
            notes=[f"displayName={data.get('displayName', mod_id)}, loadOrder={data.get('loadOrder', 0)}"],
        )
        if "UWormModManagerSubsystem" in known_symbols:
            self._add_edge(node_id, "UWormModManagerSubsystem", "LOADED_BY_MOD_SDK", rel)
        raw_ids = set(RE_IDENT.findall(raw)) & known_symbols
        for tid in raw_ids:
            self._add_edge(node_id, tid, "MOD_TARGETS_TYPE", rel)
        for key, target_cls in [
            ("weapons", "UWormWeaponDefinition"),
            ("schemes", "UWormSchemeAsset"),
            ("voxelMaterials", "UWormVoxelMaterialAsset"),
        ]:
            if key in data and target_cls in known_symbols:
                self._add_edge(node_id, target_cls, f"MOD_DEFINES_{key.upper()}", rel)

    def _parse_header(self, rel: str, mod: str, raw: str, header_includes: list[tuple[str, str]]):
        clean = strip_comments(raw)
        for inc in RE_INCLUDE.findall(clean):
            header_includes.append((rel, inc))

        # Track file-level delegates
        file_delegates = [f"{m.group(2)} ({m.group(1)})" for m in RE_DELEGATE.finditer(clean)]

        for m in RE_TYPE_DECL.finditer(clean):
            kw = m.group(1).strip()
            name = m.group(2).strip()
            bases_raw = (m.group(3) or "").strip()
            decl_start = m.start()
            open_brace = m.end() - 1
            close_brace = find_matching_brace(clean, open_brace)
            body = clean[open_brace + 1 : close_brace]
            line_no = raw[:decl_start].count("\n") + 1

            # Check preceding 350 chars for UCLASS / USTRUCT / UINTERFACE / UENUM
            prefix = clean[max(0, decl_start - 350) : decl_start]
            ue_macro = ""
            specifiers = ""
            macro_matches = list(RE_UE_MACRO.finditer(prefix))
            if macro_matches:
                last_m = macro_matches[-1]
                # Ensure no semicolon or closing brace between macro and declaration
                between = prefix[last_m.end() :]
                if ";" not in between and "}" not in between:
                    ue_macro = last_m.group(1)
                    specifiers = re.sub(r"\s+", " ", last_m.group(2)).strip()

            kind = ue_macro if ue_macro else kw
            bases = []
            if bases_raw:
                for part in bases_raw.split(","):
                    b = re.sub(r"\b(public|protected|private|virtual)\b", "", part).strip()
                    b = b.split("<")[0].strip()
                    if b:
                        bases.append(b)

            props = []
            prop_types = set()
            for pm in RE_UPROPERTY.finditer(body):
                p_spec = re.sub(r"\s+", " ", pm.group(1)).strip()
                p_type = re.sub(r"\s+", " ", pm.group(2)).strip()
                p_name = pm.group(3).strip()
                props.append(f"{p_type} {p_name}" + (f" [{p_spec}]" if p_spec else ""))
                for ident in RE_IDENT.findall(p_type):
                    prop_types.add(ident)

            funcs = []
            for fm in RE_UFUNCTION.finditer(body):
                f_spec = re.sub(r"\s+", " ", fm.group(1)).strip()
                f_sig = re.sub(r"\s+", " ", fm.group(2)).strip()
                tag = " [BlueprintNativeEvent]" if "BlueprintNativeEvent" in f_spec else (f" [{f_spec}]" if f_spec else "")
                funcs.append(f"{f_sig}{tag}")

            self._add_node(
                name,
                kind=kind,
                module=mod,
                file=rel,
                line=line_no,
                ue_macro=ue_macro,
                specifiers=specifiers,
                bases=bases,
                properties=props[:20],
                functions=funcs[:25],
                delegates=file_delegates if kw == "class" else [],
            )
            self.file_to_symbols.setdefault(rel, []).append(name)

            # Inheritance / Interface edges
            for b in bases:
                # Map IInterface -> UInterface if present
                rel_type = "IMPLEMENTS_INTERFACE" if b.startswith("I") and len(b) > 2 and b[1].isupper() else "INHERITS"
                self._add_edge(name, b, rel_type, rel)
                if rel_type == "IMPLEMENTS_INTERFACE":
                    u_iface = "U" + b[1:]
                    self._add_edge(name, u_iface, "IMPLEMENTS_UINTERFACE", rel)

            # Within=... UE5 specifier edge
            within_m = re.search(r"Within\s*=\s*([A-Za-z_][A-Za-z0-9_]*)", specifiers)
            if within_m:
                w_target = within_m.group(1)
                self._add_edge(name, f"U{w_target}", "WITHIN_OUTER", rel)
                self._add_edge(name, f"A{w_target}", "WITHIN_OUTER", rel)

            # UPROPERTY type reference edges
            for pt in prop_types:
                if pt != name:
                    self._add_edge(name, pt, "HAS_PROPERTY_TYPE", rel)

    def query_impact(self, symbol: str, hops: int = 2, include_cpp_refs: bool = True) -> str:
        self.ensure_fresh()
        hops = max(1, min(3, hops))
        q = symbol.strip()
        if not q:
            return "Error: empty symbol query."

        # Exact match first, then case-insensitive exact, then substring
        matches = [k for k in self.nodes if k == q]
        if not matches:
            matches = [k for k in self.nodes if k.lower() == q.lower()]
        if not matches:
            matches = [k for k in self.nodes if q.lower() in k.lower()]

        if not matches:
            return f"No symbol matching '{q}' found in {len(self.nodes)} indexed nodes."

        seeds = matches[:3]
        allowed_edges = [
            e for e in self.edges
            if include_cpp_refs or e["rel"] != "REFERENCES_IN_CPP"
        ]

        out_adj: dict[str, list[dict]] = {}
        in_adj: dict[str, list[dict]] = {}
        for e in allowed_edges:
            out_adj.setdefault(e["src"], []).append(e)
            in_adj.setdefault(e["dst"], []).append(e)

        visited = set(seeds)
        queue = deque((s, 0) for s in seeds)
        hop_layers: dict[int, list[str]] = {1: [], 2: [], 3: []}

        while queue:
            curr, depth = queue.popleft()
            if depth >= hops:
                continue
            next_depth = depth + 1
            for e in out_adj.get(curr, []) + in_adj.get(curr, []):
                nxt = e["dst"] if e["src"] == curr else e["src"]
                if nxt not in visited:
                    visited.add(nxt)
                    hop_layers[next_depth].append(nxt)
                    queue.append((nxt, next_depth))

        lines = [f"# Impact Subgraph: `{', '.join(seeds)}` (hops={hops})"]

        for s in seeds:
            n = self.nodes[s]
            lines.append(f"\n## Target: `{n['id']}` ({n['kind']} | Module: `{n['module']}`)")
            if n["file"]:
                lines.append(f"- **File:** `{n['file']}:{n['line']}`")
            if n["specifiers"]:
                lines.append(f"- **UE5 Specifiers:** `{n['specifiers']}`")
            if n["bases"]:
                lines.append(f"- **Bases/Interfaces:** `{', '.join(n['bases'])}`")
            if n["properties"]:
                lines.append("- **Key UPROPERTYs:** " + "; ".join(f"`{p}`" for p in n["properties"][:10]))
            if n["functions"]:
                lines.append("- **Key UFUNCTIONs:** " + "; ".join(f"`{f}`" for f in n["functions"][:12]))
            if n["delegates"]:
                lines.append("- **Delegates:** " + "; ".join(f"`{d}`" for d in n["delegates"]))

        # Direct 1-hop edges connected to seeds
        direct_in = [e for s in seeds for e in in_adj.get(s, [])]
        direct_out = [e for s in seeds for e in out_adj.get(s, [])]

        lines.append("\n## 1-Hop Direct Dependencies")
        if direct_in:
            lines.append("- **Incoming (Affected by changes to target):**")
            for e in direct_in[:30]:
                src_node = self.nodes.get(e["src"], {})
                f_info = f" (`{src_node['file']}`)" if src_node.get("file") else ""
                lines.append(f"  - `{e['src']}` --[{e['rel']}]--> `{e['dst']}`{f_info}")
        if direct_out:
            lines.append("- **Outgoing (Target depends on):**")
            for e in direct_out[:30]:
                dst_node = self.nodes.get(e["dst"], {})
                f_info = f" (`{dst_node['file']}`)" if dst_node.get("file") else ""
                lines.append(f"  - `{e['src']}` --[{e['rel']}]--> `{e['dst']}`{f_info}")
        if not direct_in and not direct_out:
            lines.append("- None")

        if hops >= 2 and hop_layers[2]:
            lines.append("\n## 2-Hop Ripple Impact (Transitive Neighbors)")
            for nid in hop_layers[2][:35]:
                n = self.nodes.get(nid, {})
                f_info = f" | `{n['file']}`" if n.get("file") else ""
                lines.append(f"- `{nid}` ({n.get('kind', '?')}, `{n.get('module', '?')}`{f_info})")

        if hops >= 3 and hop_layers[3]:
            lines.append("\n## 3-Hop Outer Ring")
            lines.append("- " + ", ".join(f"`{nid}`" for nid in hop_layers[3][:30]))

        return "\n".join(lines)

    def search_symbols(self, query: str, kind: str = "all") -> str:
        self.ensure_fresh()
        q = query.strip().lower()
        k_filter = kind.strip().lower()
        hits = []
        for nid, n in sorted(self.nodes.items()):
            if k_filter != "all" and n["kind"].lower() != k_filter:
                continue
            blob = " ".join([
                nid, n["kind"], n["module"], n["file"], n["specifiers"],
                " ".join(n["bases"]), " ".join(n["functions"]), " ".join(n["properties"])
            ]).lower()
            if not q or q in blob:
                hits.append(n)

        if not hits:
            return f"No symbols matched query='{query}', kind='{kind}'."

        lines = [f"Found {len(hits)} symbol(s) (showing up to 40):"]
        for n in hits[:40]:
            bases_str = f" : {', '.join(n['bases'])}" if n["bases"] else ""
            lines.append(f"- `{n['id']}{bases_str}` [{n['kind']} | {n['module']}] -> `{n['file']}`")
        return "\n".join(lines)

    def get_architecture_map(self, module: str = "all") -> str:
        self.ensure_fresh()
        m_filter = module.strip().lower()
        lines = [
            f"# WormsMayhemUE5 Structural Graph ({len(self.nodes)} nodes, {len(self.edges)} edges)",
            "\n## Modules & Build.cs Dependencies",
        ]
        for nid, n in sorted(self.nodes.items()):
            if n["kind"] == "Module":
                deps = [e["dst"] for e in self.edges if e["src"] == nid and e["rel"] == "MODULE_DEPENDS_ON"]
                notes = f" ({'; '.join(n['notes'])})" if n["notes"] else ""
                lines.append(f"- **{nid}**{notes}: `{', '.join(deps) if deps else 'none'}`")

        lines.append("\n## Indexed C++ Types by Module")
        by_mod: dict[str, list[dict]] = {}
        for nid, n in sorted(self.nodes.items()):
            if n["kind"] in {"UCLASS", "USTRUCT", "UINTERFACE", "class", "struct", "ModManifest"}:
                if m_filter != "all" and n["module"].lower() != m_filter:
                    continue
                by_mod.setdefault(n["module"], []).append(n)

        for mod_name, items in sorted(by_mod.items()):
            lines.append(f"### {mod_name} ({len(items)})")
            for n in items:
                bases = f" : {', '.join(n['bases'])}" if n["bases"] else ""
                bne = [f.split("(")[0].split()[-1] for f in n["functions"] if "BlueprintNativeEvent" in f]
                bne_str = f" | ModHooks={','.join(bne)}" if bne else ""
                lines.append(f"- `{n['id']}{bases}` ({n['kind']}) `{n['file']}`{bne_str}")

        return "\n".join(lines)


TOOLS_SCHEMA = [
    {
        "name": "query_impact",
        "description": (
            "Query a 2-hop dependency & impact subgraph for any C++ class, USTRUCT, UINTERFACE, "
            "or module in WormsMayhemUE5. Use this BEFORE reading multiple .h/.cpp files or grepping "
            "to see inheritance, UE5 specifiers, FInstancedStruct payload links, and .cpp callers."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "symbol": {
                    "type": "string",
                    "description": "Class, struct, interface, or module name (e.g. 'AWormVoxelWorld', 'IWormSimulationBlocker', 'FWormCraterPayload')."
                },
                "hops": {
                    "type": "integer",
                    "description": "Traversal depth (1-3, default 2).",
                    "default": 2
                },
                "include_cpp_refs": {
                    "type": "boolean",
                    "description": "Include cross-file references found in .cpp implementations (default true).",
                    "default": True
                }
            },
            "required": ["symbol"]
        }
    },
    {
        "name": "search_symbols",
        "description": (
            "Search indexed C++ symbols, UE5 macros (BlueprintNativeEvent, Within, UINTERFACE), "
            "or folders (Voxel, Turn, Movement, Weapons, WormsModSDK)."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "query": {
                    "type": "string",
                    "description": "Substring or keyword (e.g. 'BlueprintNativeEvent', 'Payload', 'Voxel', 'Rope')."
                },
                "kind": {
                    "type": "string",
                    "description": "Filter by node kind: 'all', 'UCLASS', 'USTRUCT', 'UINTERFACE', 'Module', 'ModManifest'.",
                    "default": "all"
                }
            },
            "required": ["query"]
        }
    },
    {
        "name": "get_architecture_map",
        "description": (
            "Get a compact structural overview of all modules, Build.cs dependencies, C++ classes, "
            "and BlueprintNativeEvent mod hooks across the repository."
        ),
        "inputSchema": {
            "type": "object",
            "properties": {
                "module": {
                    "type": "string",
                    "description": "Filter by module name (e.g. 'WormsCore', 'WormsModSDK') or 'all'.",
                    "default": "all"
                }
            }
        }
    }
]


def send_response(msg: dict):
    out = json.dumps(msg, ensure_ascii=False)
    sys.stdout.write(out + "\n")
    sys.stdout.flush()


def main():
    repo_root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path.cwd()
    index = CodeGraphIndex(repo_root)
    index.ensure_fresh()
    sys.stderr.write(f"[worms-graph] Indexed {len(index.nodes)} nodes, {len(index.edges)} edges at {repo_root}\n")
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
        method = req.get("method", "")
        params = req.get("params") or {}

        # Notifications (no id) require no response
        if req_id is None:
            continue

        if method == "initialize":
            send_response({
                "jsonrpc": "2.0",
                "id": req_id,
                "result": {
                    "protocolVersion": "2024-11-05",
                    "capabilities": {"tools": {}},
                    "serverInfo": {"name": "worms-code-graph", "version": "1.0.0"},
                },
            })
        elif method == "ping":
            send_response({"jsonrpc": "2.0", "id": req_id, "result": {}})
        elif method == "tools/list":
            send_response({"jsonrpc": "2.0", "id": req_id, "result": {"tools": TOOLS_SCHEMA}})
        elif method == "tools/call":
            tool_name = params.get("name", "")
            args = params.get("arguments") or {}
            try:
                if tool_name == "query_impact":
                    text = index.query_impact(
                        symbol=str(args.get("symbol", "")),
                        hops=int(args.get("hops", 2)),
                        include_cpp_refs=bool(args.get("include_cpp_refs", True)),
                    )
                elif tool_name == "search_symbols":
                    text = index.search_symbols(
                        query=str(args.get("query", "")),
                        kind=str(args.get("kind", "all")),
                    )
                elif tool_name == "get_architecture_map":
                    text = index.get_architecture_map(
                        module=str(args.get("module", "all")),
                    )
                else:
                    text = f"Unknown tool: {tool_name}"
                send_response({
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "result": {"content": [{"type": "text", "text": text}]},
                })
            except Exception as exc:
                send_response({
                    "jsonrpc": "2.0",
                    "id": req_id,
                    "result": {
                        "isError": True,
                        "content": [{"type": "text", "text": f"Tool error: {exc}"}],
                    },
                })
        else:
            send_response({
                "jsonrpc": "2.0",
                "id": req_id,
                "error": {"code": -32601, "message": f"Method not found: {method}"},
            })


if __name__ == "__main__":
    main()
