# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-09 · `DefaultPawnClass = AWormCharacter::StaticClass()` (TNotNull-Crash-Fix in `AWormGameMode`) · `SpawnVoxelIsland()` mit Duplicate-Guard · `SpawnLightingFallback()` nutzt `USkyAtmosphereComponent` + `USkyLightComponent` + `UDirectionalLightComponent` · `TestIsland.umap` regeneriert (load-or-create Logic, SkyAtmosphere-Actor) · Build grün (Editor + Game) · 26/26 Automation-Tests grün · Branch `main`

## Current State

### UE-5.8-Projektkonfiguration
- `.uproject`: EngineAssociation `5.8`. Plugins: GeometryScripting, GeometryProcessing, WormsBaseGame, WormsModSDK
- `Source/*.Target.cs`: `BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8`
- `build_ue5.ps1`: Default-EngineDir `D:\Epic Games\UE_5.8\UE_5.8`
- `Binaries/Win64`: Editor-DLLs + `WormsMayhem.exe` (Game-Target Win64 Development)
- `Config/DefaultEngine.ini`: GlobalDefaultGameMode `/Script/WormsCore.AWormGameMode`, Startup/DefaultMap `/Game/Maps/TestIsland`

### Module & Assets
- **WormsCore/Voxel**: `AWormVoxelWorld` (Spatial-Hash, Material-Registry), `UWormVoxelChunkComponent` (16³ SDF, Material-IDs), `FWormChunkMesherTask` (async, Vertex-Colors), `WormsIsland::EvalIslandDensity` + `EvalIslandMaterialId`
- **WormsCore/Turn**: `UWormTurnStateMachine`, States: `TurnStart`, `Aim` (`PlayerControl`), `Retreat`, `PostActionResolve`, `TurnEnd` — PhaseTag via Native Gameplay Tags (`WormsCoreTags.h`), Init in Konstruktoren + `OnEnterState()`
- **WormsCore/Movement**: `AWormCharacter` (Health, `PeakFallSpeed`, Knockback, Status, `IWormSimulationBlocker`), `UWormMovementComponent` (`CMOVE_NinjaRope`, `CMOVE_Jetpack`, `CMOVE_Parachute`), `UWormRopeComponent` (`WrapPoints`, `bAllowRopeAttach`), `UWormInputConfig` (C++-Klasse)
- **WormsCore/Weapons**: `UWormBallisticsComponent` (`1/120s` Substeps, `PredictTrajectory`), `AWormProjectileBase`, `UWormPayloadRegistry` (Crater/Knockback/Cluster/Status), `UWormWeaponDefinition` (`DefaultPayloadName` + `EnsureDefaultPayload()`, `AWormGameMode::PopulateWeaponPayloads()` in `InitGame`)
- **WormsCore/GameMode**: `AWormGameMode` (Team-Queues, Wind, `ActiveScheme`, `TurnStates`, `SetViewTargetWithBlend`, Projektil-Kamera, `DefaultHUDWidgetClass`, `SpawnLightingFallback` für DirectionalLight + SkyLight + SkyAtmosphere-Component bei fehlendem Lighting im Map)
- **WormsCore/UI**: `UWormHUDWidget` (Delegate-basiert, null Tick-Polling)
- **WormsModSDK**: `UWormModManagerSubsystem` (`Mods/*/mod.json`, Payload-Overrides, `schemes[]` mit Safe-Clamping, Runtime-WAV-Voicebank-Loader, `.pak`-Mount + Clean-Unmount via `RemovePlatformFile` in `Deinitialize()`; Mount läuft vor `LoadMods()` + erzwungenem AssetRegistry-Scan)
- **Content & Plugins**: `Content/Maps/TestIsland.umap`, `Content/Weapons/` (8 Waffen-DAs mit `DefaultPayloadName`), `Plugins/WormsBaseGame/Content/` (`VoxelMaterials/DA_Mat_*`, `UI/WBP_WormHUD`), `Mods/ExampleCommunityMod/` (`mod.json`, `ExampleMod.pak`)
- **Tools/**: `CodeGraphMCP/worms_graph_mcp.py`, `Scripts/` (`create_test_map.py`, `create_voxel_materials.py`, `create_hud_widget.py`, `set_weapon_default_payloads.py`, `create_input_assets.py`)

### Greybox-Visuals (P5.1, 2026-12-09)
- **Character**: `GreyboxMesh` (Cube-Scale 0.6/0.6/1.6, Kapsel-Proxy) + `GreyboxNose` (Zylinder-Richtung) in `AWormCharacter`-Konstruktor; Input-Fallback `/Game/Input/DA_WormInputConfig` via `StaticLoadObject` in `PostInitializeComponents`
- **Projektil**: `GreyboxMesh` (Sphere-Scale 0.25) in `AWormProjectileBase`
- **Ninja-Seil**: `RopeSegmentInstances` (ISM Cylinder) in `UWormRopeComponent`, live via `UpdateRopeVisuals()` bei `FireRope`/`DetachRope`/`AdjustLength`
- **Ballistik**: Trajectory-Preview-Dots (ISM Sphere 0.3) bereits via `ShowTrajectory()`/`HideTrajectory()` in `UWormBallisticsComponent`
- **Voxel**: `/Game/Materials/M_VoxelTerrain` (VertexColor) lazy-load in `InitializeFromDensityFunction`; `Content/Materials/M_VoxelTerrain.uasset` vorhanden
- **BasicShapes-Hinweis**: UE 5.8 hat KEINE `/Engine/BasicShapes/Capsule` → Cube-Proxy statt Kapsel

## Abgeschlossene Meilensteine
- [x] **P0 – Build-Setup**: UE 5.8 Headless-Build (`build_ue5.ps1`) + Game-Target (`WormsMayhem.exe`)
- [x] **P1 – Core Prototype**: `TestIsland.umap`, prozedurale Voxel-Insel, `AWormCharacter`-Spawn/Possess, 3rd-Person ↔ Aim Kamera, Bazooka-Krater
- [x] **P2 / P2.2 – Vertical Slice**: Ninja-Seil-Wrapping, Turn-State-Machine, 8 Waffen-DAs + Runtime-Payload-Hydration (`UWormPayloadRegistry`), `ExampleCommunityMod`-Loading, `QWEN.md` Sync
- [x] **P3 – Gameplay-Loop (Pakete B, C, E)**: `EnhancedInput`-Bindings, Jetpack/Parachute/Rope, 3D-Ballistik-Vorhersage, Fallschaden, Knockback/Status-DoT, OOB-Kill-Z, Delegate-HUD (`UWormHUDWidget` + `WBP_WormHUD`)
- [x] **P4 – Modding & Polish (Pakete A, D, E)**: JSON-Payload-Overrides, `schemes[]`-Loader, Voxel-Material-Schichtung (`Grass`/`Dirt`/`Rock`/`Bedrock`), WAV-Voicebanks, Kamera-Blends & Audio-Hooks (26/26 Automation-Tests grün)

## P5 – Playable Standalone, Taktik-Tiefe & Packaging (Next Actionable Steps)

### P5.1 – In-Game-Verdrahtung & Standalone-Spielbarkeit
- [x] **EnhancedInput-Assets & Default-Zuweisung**: Headless UE-Python-Skript (`Tools/Scripts/create_input_assets.py`) erstellen, das `UInputAction`s (`IA_Move`, `IA_Jump`, `IA_Look`, `IA_ToggleAim`, `IA_FireRope`, `IA_RopeLength`, `IA_Jetpack`, `IA_Parachute`, `IA_CycleWeapon`, `IA_ChargeFire`), `IMC_WormDefault` (WASD, Space, Maus, RMB, E, Mausrad, Q, F, Tab, LMB) und `DA_WormInputConfig` unter `Content/Input/` erzeugt und als Default in `AWormCharacter` / `AWormGameMode` hinterlegt
- [x] **Sichtbare 3D-Zielparabel & VertexColor-Material**: Im Aim-Modus `PredictTrajectory()`-Punkte über instanziierte Meshes/Spline-Dots (statt reiner Editor-`DrawDebugLine`) rendern und sicherstellen, dass `UWormVoxelChunkComponent` ein Default-Material mit `VertexColor`-Node nutzt (damit `Grass`/`Dirt`/`Rock`/`Bedrock` in `WormsMayhem.exe` farbig erscheinen)
- [x] **Standalone-Smoke-Test (`WormsMayhem.exe`)**: `WormsMayhem.exe` starten (0 extra VRAM-Last) und Bewegung, Ninja-Seil, Waffenwechsel, Schusskraft, Explosion, HUD-Updates und Hot-Seat-Turn-Wechsel visuell prüfen
  - **Hinweis (Blocker, alt)**: Headless-Start crasht in `LogAssetRegistry`/BufferReader-Assertion — reproduziert in Logs `WormsMayhem-backup-2026.12.09-01.39.47.log` + `-01.41.12.log` (vor Greybox-Edits). Cache-Clearing half nicht. Nicht Teil dieser Regression; separates Ticket nöti
- [x] **Runtime-Spawning & Kamera-Fixes**: `DefaultPawnClass = nullptr` in `AWormGameMode`-Konstruktor (verhindert `DefaultPawn0` vor `PlayerController0`), `SpawnVoxelIsland()` mit `TActorIterator`-Guard gegen Duplicate-Spawns, `SpawnLightingFallback()` nutzt `USkyAtmosphereComponent` + `USkyLightComponent` + `UDirectionalLightComponent` als Fallback, `TestIsland.umap` via `Tools/Scripts/create_test_map.py` regeneriert (load-or-create Logic), SkyAtmosphere-Actor in Map via Python-Skript
- [ ] **GameMode-Fallback im `-game`-Editor-Build**: Log-Warnung `Failed to find object 'Class /Script/WormsCore.AWormGameMode'` beim Map-Load von `TestIsland` (`-game` via `UnrealEditor-Cmd.exe`); Engine faellt auf `GameModeBase` zurueck → `AWormGameMode::InitGame`/`StartPlay` laufen nicht (kein Turn-Loop, kein Voxel-Spawn, keine Waffen). Verdacht: WormsCore-Module-Bundle wird vor `GlobalDefaultGameMode`-Auflösung nicht geladen; prüfen ob `AWormGameMode`-Referenz im Map/`DefaultEngine.ini`-Kette zufrueh resolvebar ist oder `LoadingPhase`/`PostEngineInit`-Load nachzieht. Reproduktion: `UnrealEditor-Cmd.exe WormsMayhem.uproject -game -NullRHI -ExecCmds="Quit"` → Log `WormsMayhem.log`

### P5.2 – Klassische Worms-Taktik-Mechaniken
- [ ] **Munitions-Limit & Turn-Skip**: `AmmoCount` (`-1` = unendlich) und `RetreatTimeOverride` pro `UWormWeaponDefinition` ergänzen + `SkipTurn`-Action in `AWormCharacter` / `UWormInputConfig`
- [ ] **Sudden Death & Wasseranstieg**: `SuddenDeathTurnThreshold` und `WaterRisePerTurn` in `UWormSchemeAsset` ergänzen; ab Runden-Limit in `UWormTurnStateTurnStart` Wasserpegel (`KillZ` + sichtbare Wasser-Plane) anheben
- [ ] **Airdrop-Crates (`AWormCratePickup`)**: Fallschirm-Kisten (HP oder zufällige Waffe) mit `IWormSimulationBlocker` bei `TurnStart` spawnen und bei Wurm-Kollision einsammeln

### P5.3 – Packaging & Mod-Distribution
- [ ] **Headless Cook & Package (`Win64`)**: `RunUAT.bat BuildCookRun` für `WormsMayhem` (`Win64 Development`) testen und sicherstellen, dass `/Game/Weapons/*`, `WormsBaseGame`-Assets und externe `Mods/*/` im gepackten Build geladen werden