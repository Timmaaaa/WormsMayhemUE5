---
trigger: always_on
---

# WormsMayhemUE5 Project Rules & Living State Sync

Before planning, editing C++ code, or answering architectural questions in this repository, you MUST read and obey:
1. `QWEN.md` — Engine version (**Unreal Engine 5.8**), module structure (`WormsCore`, `WormsModSDK`, `WormsBaseGame`), No-Bedrock terrain rule, Strict Definition of Done (no `[~]` partial marks), and `worms-graph` MCP usage.
2. `ROADMAP.md` — Long-term milestone priorities (Phase 1–5: Pre-Alpha → Alpha → OpenWorld/Map-Creator → Beta).
3. `CURRENT_STATE_AND_TODOs.md` — Current daily engineering status, completed packages, and active blockers.

## Mandatory Synchronization Rules
- **Acknowledge Context:** On your first action in a session, inspect `CURRENT_STATE_AND_TODOs.md` and `ROADMAP.md` so you never duplicate completed work or violate existing architecture (`UWormSchemeAsset`, `UWormPayloadRegistry`, `IWormSimulationBlocker`).
- **Keep Both Files Updated:** After completing any feature or fix, run `.\build_ue5.ps1` (must exit `0`) and the relevant `UnrealEditor-Cmd.exe` Automation Tests, then update `[x]` checkboxes and `Last Updated` in both `ROADMAP.md` and `CURRENT_STATE_AND_TODOs.md`.
- **Shared Repo Hygiene:** Keep `QWEN.md`, `ROADMAP.md`, and `CURRENT_STATE_AND_TODOs.md` cleanly synchronized so both Antigravity and the local Qwen Code CLI see the exact same state.

## Code Graph MCP (`worms-graph`) — Mandatory First Step
- Always call `query_impact(symbol, hops=2)` or `search_symbols(...)` on the `worms-graph` MCP server **before** reading multiple `.h`/`.cpp` files or grepping across `Source/` and `Plugins/`.
- Only open the exact header and source files returned by the 2-hop dependency subgraph.