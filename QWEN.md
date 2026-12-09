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
- Konsultiere `ROADMAP.md` bei neuen Feature-Anfragen oder Architektur-Entscheidungen, um Meilenstein-Prioritäten (Phase 1–5: Pre-Alpha → Alpha → OpenWorld/Map-Creator → Beta) und Systemgrenzen (`UWormSaveGame`, `UWormProgressionSubsystem`, `UWormModManagerSubsystem`) einzuhalten.
- Hake abgeschlossene Meilenstein-Punkte in `ROADMAP.md` (`[x]`) ab, sobald ein komplettes Feature-Paket inkl. Automation-Tests abgeschlossen ist.

## Build-Aufruf (Windows / cmd.exe)
- Rufe `.ps1`-Skripte niemals direkt als `.\build_ue5.ps1` auf, sondern immer über `.\build_ue5.cmd` oder `pwsh -NoProfile -ExecutionPolicy Bypass -File .\build_ue5.ps1`.
- Nutze in Shell-Befehlen keine Unix-Tools wie `head` oder `tail` (verwende stattdessen PowerShell `Select-Object -First 100` oder `findstr`).

## Web Search (`duckduckgo` MCP)
- Never guess unfamiliar Unreal Engine 5.8 headers, API signatures, or obscure UBT/linker errors—call `ddg_search` (and `ddg_read_url` with `max_chars <= 6000` if needed) to verify first.
- Prefer local `worms-graph` and repo files for project code; use `duckduckgo` only for external engine/API facts.
