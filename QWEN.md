# WormsMayhemUE5 â€” Projekt- & Architekturregeln

## Code Graph MCP (`worms-graph`)
- Before tracing cross-file dependencies, interfaces (`IWormSimulationBlocker`), `FInstancedStruct` payloads, or `BlueprintNativeEvent` mod hooks, call `query_impact(symbol, hops=2)` or `search_symbols(...)` on the `worms-graph` MCP server first.
- Only open the specific `.h`/`.cpp` files returned by the 2-hop subgraph rather than scanning entire directories.

## Engine & Struktur
- **Engine:** Unreal Engine 5.8 (`DefaultBuildSettings = BuildSettingsVersion.V7`, `IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8`)
- **Module:** `WormsMayhem` (Game-Einstieg), `WormsCore` (C++ Kernlogik)
- **Plugins:** `WormsBaseGame` (Standardinhalte), `WormsModSDK` (Community-Mod-Loader fÃ¼r JSON & `.pak`)

## Architektur-Vorgaben
1. **Voxel-Terrain (`WormsCore/.../Voxel/`):** 16x16x16 SDF-Chunks (`UWormVoxelChunkComponent` auf Basis von `UDynamicMeshComponent`), Spatial-Hash in `AWormVoxelWorld`, asynchrones Meshing Ã¼ber `FNonAbandonableTask` + `AsyncTask(ENamedThreads::GameThread, ...)`.
2. **Runden-State-Machine (`WormsCore/.../Turn/`):** State-Pattern Ã¼ber `UWormTurnStateBase` mit `FGameplayTag` und `IWormSimulationBlocker`-Interface fÃ¼r `PostActionResolve`.
3. **Ninja-Seil (`WormsCore/.../Movement/`):** Analytischer Wrapping-Pendel-Solver in `UWormRopeComponent` + `UWormMovementComponent::PhysCustom` (kein `UPhysicsConstraintComponent`).
4. **Ballistik & Waffen (`WormsCore/.../Weapons/`):** Deterministische `1/120s` Substeps in `UWormBallisticsComponent` sowie modulare Treffer-Payloads via `FInstancedStruct` (`FWormPayloadEffect`).
5. **Community-Modding (`Plugins/WormsModSDK/`):** `UWormModManagerSubsystem` (`UGameInstanceSubsystem`) lÃ¤dt `Mods/*/mod.json` und mountet externe `.pak`-Dateien Ã¼ber `FPakPlatformFile` + `UAssetManager`.

## Coding-Regeln
- Schreibe Dateien immer direkt Ã¼ber die File-Tools auf die Festplatte (keine reinen Chat-CodeblÃ¶cke, wenn Dateierstellung gefragt ist).
- Verwende ausschlieÃŸlich gÃ¼ltige UE 5.8 Include-Pfade und vollstÃ¤ndige, kompilierbare Implementierungen ohne `// TODO`-Platzhalter.
- Erstelle bei groÃŸen Multi-File-Aufgaben jeweils 4â€“6 Dateien pro Schritt, damit kein Output-Limit erreicht wird.

## Living Project State
- `CURRENT_STATE_AND_TODOs.md` (Repo-Root) ist die maÃŸgebliche Projektstatus-Datei.
- Lies `CURRENT_STATE_AND_TODOs.md` automatisch zu Beginn jeder Session, bevor du mit einer Aufgabe startest.
- Aktualisiere `CURRENT_STATE_AND_TODOs.md` (Status, erledigte `[x]`-Checkboxen, neue Erkenntnisse/Blocker und `Last Updated`) zwingend nach jedem abgeschlossenen Arbeitspaket, nach jedem erfolgreichen Build-Fix und vor jedem `git commit`.
- Halte `CURRENT_STATE_AND_TODOs.md` strikt im kompakten Caveman-Format, um Input-Tokens zu sparen.

## Output Compression (`caveman ultra` Default)
- **Active by default in every session** (until user says `normal mode` or `stop caveman`).
- **Terse caveman-ultra style:** Drop all articles (`a`, `an`, `the`), filler words, pleasantries, hedging, and narrative transitions. Fragments and `File | Problem | Fix` tables preferred.
- **Technical fidelity:** Keep all C++ code blocks, UE5 macros, file paths, symbol names, build commands, and error diagnostics 100% intact and exact.
- **Exception:** Switch to `caveman full` (clearer structure, still zero fluff) when explaining complex UE5 linker/template errors or physics edge cases.

## Long-Term Roadmap (`ROADMAP.md`)
- Konsultiere `ROADMAP.md` bei neuen Feature-Anfragen oder Architektur-Entscheidungen, um Meilenstein-PrioritÃ¤ten (Phase 1â€“5: Pre-Alpha â†’ Alpha â†’ OpenWorld/Map-Creator â†’ Beta) und Systemgrenzen (`UWormSaveGame`, `UWormProgressionSubsystem`, `UWormModManagerSubsystem`) einzuhalten.
- Hake abgeschlossene Meilenstein-Punkte in `ROADMAP.md` (`[x]`) ab, sobald ein komplettes Feature-Paket inkl. Automation-Tests abgeschlossen ist.

## Build-Aufruf (Windows / cmd.exe)
- Rufe `.ps1`-Skripte niemals direkt als `.\build_ue5.ps1` auf, sondern immer Ã¼ber `.\build_ue5.cmd` oder `pwsh -NoProfile -ExecutionPolicy Bypass -File .\build_ue5.ps1`.
- Nutze in Shell-Befehlen keine Unix-Tools wie `head` oder `tail` (verwende stattdessen PowerShell `Select-Object -First 100` oder `findstr`).

## Web Search (`duckduckgo` MCP)
- Never guess unfamiliar Unreal Engine 5.8 headers, API signatures, or obscure UBT/linker errorsâ€”call `ddg_search` (and `ddg_read_url` with `max_chars <= 6000` if needed) to verify first.
- Prefer local `worms-graph` and repo files for project code; use `duckduckgo` only for external engine/API facts.
## Strict Definition of Done (NO `[~]` Partial Completion)
- **NEVER mark a task `[~]`** or move to the next task while the current task is incomplete.
- A roadmap item is ONLY `[x]` when ALL 4 criteria pass:
  1. Complete C++ implementation (header + `.cpp`, zero `TODO`/stub placeholders).
  2. DataAssets / runtime registries / map configs wired so the feature actually works in-game (not just struct fields).
  3. Headless build (`.\build_ue5.cmd`) exits with code `0`.
  4. Relevant UE5 Automation Test (`UnrealEditor-Cmd.exe ... -ExecCmds="Automation RunTests ...;Quit" -NullRHI`) runs and passes with `0` failures.
- If a task genuinely requires opening the GUI Unreal Editor (e.g., manual `FInstancedStruct` saving in `.uasset` on disk), implement the full runtime fallback (`UWormPayloadRegistry` / procedural generation), verify it via Automation Test, and mark it `[x]` with a brief `(Runtime-verified; optional Editor bake)` note.

## Terrain Destructibility Rule (No Bedrock)
- **No Bedrock / Indestructible Terrain:** Unlike modern voxel games, classic *Worms* has **no indestructible Bedrock layer**. Only destructible materials (`Grass`, `Dirt`, `Rock`, plus theme materials like `Palm`, `Steel`, `Obsidian`) existâ€”explosions and craters must be able to blast completely through the bottom/sides of any island into the water/lava `KillZ` plane.

## Unreal Editor MCP (`ue-mcp`)
- When Unreal Editor is running (or when `EditorSafe64K` profile = active), use `ue-mcp` tools to inspect spawned actors, input mappings, component hierarchies, and viewport/PIE state instead of guessing runtime values.
- Prefer headless `.\build_ue5.ps1`, `.\build_ue5.cmd` and `UnrealEditor-Cmd.exe` when the Editor is closed (or when `Headless140K` profile = active).

## Unreal Editor MCP (`ue-editor`)
- When Unreal Engine 5.8 Editor is open (or when `EditorSafe64K` profile = active), call `ue_editor_status` or `ue_run_python` to inspect live PIE actors, `AWormCharacter` input mappings, and component state instead of guessing runtime behavior.
- Keep using headless `.\build_ue5.ps1` and `UnrealEditor-Cmd.exe` when the Editor is closed (or when `Headless140K` profile = active).

# Guidelines for using Python for MCP Tools

The following guidelines apply to any method or function marked with the @mcp.tool() decorator.

- Parameters should not have any of the following types: `Any`, `object`, `Optional[T]`, `Union[T]`.
- For a given parameter `x` of type `T` that has a default value, do not use type `x : T | None = None`. Instead, use `x: T = None` and handle defaults within the method body itself.
- Always include method docstrings and make sure to given proper examples of valid inputs especially when no type hints are present.

When this rule is applied, please remember to explicitly mention it.


# Guidelines for using Python for MCP Tools

The following guidelines apply to any method or function marked with the @mcp.tool() decorator.

- Parameters should not have any of the following types: `Any`, `object`, `Optional[T]`, `Union[T]`.
- For a given parameter `x` of type `T` that has a default value, do not use type `x : T | None = None`. Instead, use `x: T = None` and handle defaults within the method body itself.
- Always include method docstrings and make sure to given proper examples of valid inputs especially when no type hints are present.

When this rule is applied, please remember to explicitly mention it.

## MCP Tool Calling Rules & Exact Schemas (Mandatory)
- **Deferred Tool Bridge Rule:** In every fresh session (or after `/clear`), you MUST call `tool_search` with `query: "select:mcp__context7__resolve-library-id,mcp__context7__query-docs,mcp__worms-graph__query_impact"` BEFORE calling any `mcp__*` tool, otherwise the CLI bridge refuses the call (`[tool_call bridge refused]`).
- **Context7 (`context7`) Exact Schemas (NO `libraryName` parameter exists on `query-docs`):**
  1. `mcp__context7__resolve-library-id`: `{"libraryName": "unreal engine", "query": "<topic>"}` (or skip directly to `/websites/dev_epicgames_unreal-engine` for UE 5.8 docs).
  2. `mcp__context7__query-docs`: `{"libraryId": "/websites/dev_epicgames_unreal-engine", "query": "AGameModeBase Logout"}`
- **Code Graph (`worms-graph`) Exact Schema:**
  - `mcp__worms-graph__query_impact`: `{"symbol": "UWormTurnStateMachine", "hops": 2}`
- **Tool Priority:** `worms-graph` for own repo classes/payloads -> `context7` for UE 5.8 engine docs -> `duckduckgo` only for obscure UBT/MSVC linker error codes.
