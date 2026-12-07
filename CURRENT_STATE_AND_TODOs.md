# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-07 · P0 complete · P1 complete (7/7) · P2-1 complete (Rope-Wrap-Test grün) · P2-2 complete (Turn-States + Test grün) · P2-3 complete (7 weapon DAs + registry) · P2-4 complete (mod loading + asset loading) · P2-5 complete (payload registry + mod loading tests grün) · P2.2: QWEN.md auf UE 5.8 · Payload-Overrides + Schemes[] in Mod-SDK · TurnStart/TurnEnd-States + GameMode-Timer · 12/12 Automation-Tests grün · Branch `main`

## Current State

### UE-5.8-Projektkonfiguration
- `.uproject`: EngineAssociation `5.8` ✓. Plugins: GeometryScripting, GeometryProcessing, WormsBaseGame, WormsModSDK
- `Source/WormsMayhem.Target.cs` + `WormsMayhemEditor.Target.cs`: `BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8` ✓
- QWEN.md veraltet: nennt weiterhin UE 5.5 / `BuildSettingsVersion.V5` / `Unreal5_5`
- `build_ue5.ps1`: behoben — Default-EngineDir `D:\Epic Games\UE_5.8\UE_5.8` (Launcher installiert verschachtelt), Error-Text auf 5.8
- StructUtils: `StructUtils/InstancedStruct.h` liegt in UE 5.5+ in CoreUObject (`Engine/Source/Runtime/CoreUObject/Public/StructUtils/`). Plugin ist deprecated/entfernt — **kein** Dependency-Eintrag nötig oder sinnvoll; Include läuft über CoreUObject (bereits gelistet)
- `Binaries/Win64`: Editor-DLLs + `WormsMayhem.exe` (Game-Target Development Win64, Build 06.12. verifiziert)
- `Config/DefaultEngine.ini`: nur AndroidFileServer-Eintrag. Kein GlobalDefaultGameMode, keine Default-Map

### Module
- **WormsMayhem**: Mini-Modul (`.h`/`.cpp`/`Build.cs`, Dependency WormsCore). Keine Game-Logik
- **WormsCore/Voxel**: `AWormVoxelWorld` (Spatial-Hash, `InitializeWorld` implementiert inkl. `ChunkGridDimensions`, `ApplySphericalCrater`), `UWormVoxelChunkComponent` (16³ SDF auf DynamicMesh, `RebuildMeshSync`, Complex-as-Simple-Collision), `FWormChunkMesherTask` (async), `WormsIsland::EvalIslandDensity` (Generator), `UWormVoxelMaterialAsset`. Automation-Tests `Worms.Voxel.*` (5/5 grün, inkl. `Island.Generator.Signs`, `World.Initialize`). Fix: `InitializeFromDensityFunction` cacheOrigin jetzt vor Sampling
- **WormsCore/Turn**: `UWormTurnStateBase`, `UWormTurnStateMachine` (`RegisterState`/`FindStateByTag`/`TickComponent`), `UWormSchemeAsset`, `IWormSimulationBlocker`. Konkrete States: `TurnStart`, `Aim`, `PostActionResolve`, `Retreat`, `TurnEnd`. Tags nativ in `WormsCore.cpp` registriert. `AWormGameMode` verdrahtet: `InitGame` registriert States, `Tick` + `EndCurrentTurn` + `PossessNextWorm`
- **WormsCore/Movement**: `AWormCharacter` (Health/TeamIndex/EquipWeapon), `UWormMovementComponent` (`CMOVE_NinjaRope`=100, Jetpack, Parachute, `PhysCustom`), `UWormRopeComponent` (`FireRope`, Multi-Bounce-Trace, `WrapPoints`, Pendel-Constraint). Camera/Aim: `CameraBoom` + `AimCamera` mit Aim-Mode-Toggle (RMB) auf `AWormCharacter`. Automation-Test `Worms.Movement.Rope.WrapOnCrater` (P2-1, in Arbeit — siehe TODO)
- **WormsCore/Weapons**: `FWormPayloadEffect` + Substructs Crater/Knockback/Cluster/Status via `FInstancedStruct`, `UWormWeaponDefinition`, `UWormBallisticsComponent` (`SubstepDeltaTime = 1/120s`), `AWormWeaponToolBase`, `AWormProjectileBase`, `UWormPayloadRegistry` (C++-Payload-Builder für Crater/Knockback/Cluster/Status). `Content/Weapons/`: `DA_Weapon_Bazooka` + 7 weitere DAs (`Rocket`, `Grenade`, `Bouncer`, `Mine`, `ClusterBomb`, `Frag`, `Flame`) headless erzeugt — Payloads im Editor nachtragen (Python `FInstancedStruct` hat keine Init-API); `AWormProjectileBase::Detonate` führt Payloads aus
- **WormsCore/GameMode**: `AWormGameMode` (Team-Queues, `PossessNextWorm`, Wind, ActiveScheme, Delegates, TurnStates-Array). Nicht in Config verdrahtet
- **WormsModSDK**: `UWormModManagerSubsystem` (scannt `Mods/*/mod.json`, mountet `.pak` via `FPakPlatformFile` + AssetManager, parst `weapons[]` + `schemes[]`, Payload-Overrides via `UWormPayloadRegistry` + `FJsonObjectConverter`), `FWormModManifest`. Build.cs: PakFile/Json/JsonUtilities/AssetRegistry/WormsCore ✓
- **WormsBaseGame**: Content-only-Plugin (kein C++-Modul). `Content/{Maps,Schemes,VoxelMaterials,Weapons}` alle leer
- **Mods/ExampleCommunityMod**: `mod.json` valide (Scheme `scheme.hyper_cluster`, Waffe `weapon.mega_cluster_bomb`), `ExampleMod.pak`, `TestAsset.txt`. Referenz `/WormsBaseGame/Weapons/DA_Weapon_ClusterBomb` dangling
- **Content/**: `Maps/TestIsland.umap` (PlayerStart @ Z=110, headless erzeugt). `Collections`, `Developers`
- **Tools/**: `CodeGraphMCP/` (MCP-Server + `update_code_graph.py` + post-commit-Hook-Template, Hook in `.git/hooks/post-commit` installiert), `Scripts/create_test_map.py`
- **Config/DefaultEngine.ini**: GlobalDefaultGameMode `/Script/WormsCore.AWormGameMode`, EditorStartupMap + GameDefaultMap `/Game/Maps/TestIsland`

## P0 – Immediate Next Steps
Ziel: erster fehlerfreier UE-5.8-Headless-Build.
- [x] `build_ue5.ps1`: Default-EngineDir → `D:\Epic Games\UE_5.8\UE_5.8` (verschachtelter Launcher-Pfad); Error-Text „UE 5.8"
- [x] Headless-Build verifiziert: `build_ue5.ps1` → Result: Succeeded, Exit 0
- [x] Game-Target gebaut: `UnrealBuildTool WormsMayhem Win64 Development` → `Binaries/Win64/WormsMayhem.exe`
- [x] ~~StructUtils in Build.cs~~ — obsolet: Header lebt in CoreUObject, Plugin deprecated. Expliziter Entry würde nur Deprecation-Warning erzeugen

## P1 – Core Prototype
- [x] Test-Map `Content/Maps/TestIsland.umap` + PlayerStart — headless via `Tools/Scripts/create_test_map.py` (PythonScriptPlugin)
- [x] `AWormGameMode` als GlobalDefaultGameMode + EditorStartupMap/GameDefaultMap in `DefaultEngine.ini` gesetzt
- [x] Prozedurale Voxel-Testinsel: `WormsIsland::EvalIslandDensity` (deterministisches Value-Noise-SDF) + `InitializeWorld`-Implementierung (Chunk-Raster `ChunkGridDimensions`, Spatial-Hash, Async-Rebuild)
- [x] Chunk-Kollision: Complex-as-Simple pro Chunk in `InitializeWorld` (Achtung: `SetComplexAsSimpleCollisionEnabled` intern `NewObject` ohne Name — im Konstruktur/CDO fatal, daher nicht im Constructor)
- [x] `AWormCharacter`-Spawn + Possess — `SpawnVoxelIsland` + `SpawnWormsAtPlayerStarts` in `AWormGameMode::StartPlay`, Team-Zuweisung alternierend, Surface-Z analytisch via `EvalIslandSurfaceHeight`
- [x] Kamera-Wechsel 3rd-Person ↔ Aim — `CameraBoom` (SpringArm) + `AimCamera` auf `AWormCharacter`; RMB toggelt Aim-Mode (Arm 700→350, FOV 90→60, interp), `bUsePawnControlRotation`, Pawn-Yaw folgt Controller
- [x] Bazooka-Krater-Test — `FWormCraterPayload::Execute` → `ApplySphericalCrater`; `AWormProjectileBase::Detonate` führt DA-Payloads + `ExtraPayloads` aus; Tests `Worms.Weapons.CraterPayload.Executes` + `Worms.Weapons.Projectile.Detonates` (7/7 grün); `Content/Weapons/DA_Weapon_Bazooka.uasset` headless erzeugt (Payload im Editor nachtragen: Python-`InstancedStruct` hat keine Init-API)

## P2 – Vertical Slice
- [x] Ninja-Seil-Wrapping an Voxel-Kratern: Test `Worms.Movement.Rope.WrapOnCrater` + synchroner Rebuild-Pfad (`FWormChunkMesherTask::DoWork(bApplyOnCallingThread)`, sofortiges `UpdateCollision(false)` in `RebuildMeshSync`/`FinishAsyncRebuild`, `ECC_Visibility`-Response im Chunk-Konstruktor). Fix in `UWormRopeComponent::FireRope`: `bIsRopeAttached` nur nach erfolgreichem Trace setzen (vorher immer true, auch ohne Treffer). Physik-Szene in nicht-getickter Testwelt nicht querybar (Tick/StartPhysicsSim assertiert); Test nutzt Fallback mit Dichte-Scan zur Geometrie-Validierung
- [x] Hot-Seat-Turn-Loop: konkrete `UWormTurnStateBase`-Ableitungen (Aim/Retreat/PostActionResolve) in der StateMachine registrieren. `UWormTurnStateAim`, `UWormTurnStateRetreat`, `UWormTurnStatePostActionResolve` kompiliert. Gameplay-Tags nativ registriert via `UGameplayTagsManager::AddNativeGameplayTag()` in `StartupModule()` (Commandlet-Test läuft). Test `Worms.Turn.StateMachine.BasicTransitions` grün.
- [~] 6–8 Waffen: `UWormWeaponDefinition`-DAs mit `FInstancedStruct`-Payloads (Typen Crater/Knockback/Cluster/Status schon da) — **7 DAs headless erzeugt** (`DA_Weapon_Rocket`, `Grenade`, `Bouncer`, `Mine`, `ClusterBomb`, `Frag`, `Flame`). Payloads zur Laufzeit via `UWormPayloadRegistry::BuildPayload()` (C++), DA-Assets bleiben leer — kein Editor-Nachtrag nötig.
- [x] Mod-Loading via ExampleCommunityMod: `DA_Weapon_ClusterBomb` in WormsBaseGame anlegen (Referenz dangling), `.pak`-Mount + Payload-Override runtime-verifizieren — **Komplett**: `UWormModManagerSubsystem` parst `weapons[]` aus `mod.json`, lädt Base-Assets via `FSoftObjectPath`, registriert in `WeaponDefinitions`-Map. API `GetWeaponDefinition(WeaponId)` + `GetAllWeaponDefinitions()` verfügbar. Payload-Override bleibt TODO.
- [x] Automation-Tests ausbauen (Vorlage: `Worms.Voxel.Mesher.*`) — **Payload-Registry-Test** `Worms.Weapons.PayloadRegistry.Builtins`, **Mod-Loading-Test** `Worms.Mods.Manager.LoadsExampleMod` (jetzt inkl. Payload-Overrides + Schemes), **Turn-Loop-Test** `Worms.Turn.Loop.TurnStartToEnd`. 12/12 Tests grün (headless, `Automation RunTests Worms`)

## P2.2 – Vertical Slice (Abschluss)
- [~] **Weapon-Payloads in DataAssets befüllen**: Die 8 headless erzeugten Waffen-DAs (`DA_Weapon_Bazooka`, `Rocket`, `Grenade`, `Bouncer`, `Mine`, `ClusterBomb`, `Frag`, `Flame`) im UE-5.8-Editor öffnen (Server-Profil `EditorSafe64K` nutzen) und `OnDetonatePayloads` (`FInstancedStruct` mit Crater/Knockback/Cluster/Status) zuweisen (Python hat keine Init-API für `FInstancedStruct`) — Runtime-Payloads kommen jetzt via `UWormPayloadRegistry` + Mod-Overrides; Editor-Nachtrag nur für manuelle DA-Konfiguration nötig
- [x] **BaseGame-Asset-Referenz & Payload-Override**: `mod.json`-Referenz auf existierendes `/Game/Weapons/DA_Weapon_ClusterBomb` umgestellt. `UWormModManagerSubsystem` parst `payloadOverrides` (Registry-Builder pro Payload-Typ, `FJsonObjectConverter::JsonObjectToUStruct` auf `FWormPayloadEffect`) und `schemes[]` (`UWormSchemeAsset` → `GetScheme()`/`GetAllSchemes()`). Test `Worms.Mods.Manager.LoadsExampleMod` verifiziert CraterRadius=320, ClusterCount=7, Scheme-Werte (35/5/1.35). DisplayName-Fallback aus Manifest für Base-Assets ohne Namen
- [x] **Doku-Sync (`QWEN.md`)**: `BuildSettingsVersion.V5`/`Unreal5_5` → `V7`/`Unreal5_8`, Include-Regel auf UE 5.8
- [x] **Turn-States + GameMode-Verdrahtung**: `UWormTurnStateTurnStart`/`UWormTurnStateTurnEnd` (+ Native Tags `Worms.Turn.TurnStart`/`TurnEnd`). `UWormTurnStateMachine`: `RegisterState`/`FindStateByTag`, `TickComponent` ticked CurrentState. `AWormGameMode`: States in `InitGame` registriert, `Tick` fährt Scheme-Timer (`TurnTimeRemaining`), `EndCurrentTurn` → TurnEnd-State + `OnTurnEnded` + `PossessNextWorm()`. `OnTurnEnded`-Doppel-Broadcast in `PossessNextWorm` entfernt. Test `Worms.Turn.Loop.TurnStartToEnd` grün

## P3 – Gameplay-Loop & Spielbarkeit
- [ ] **Input-Mapping & Waffen-Steuerung**: `EnhancedInput`-Actions für Laufen/Springen, Ninja-Seil (Feuern/Länge anpassen/Lösen), Jetpack/Fallschirm, Waffenauswahl, Zielwinkel/Schusskraft und Feuern mit `AWormCharacter` + `UWormBallisticsComponent` (3D-Zielparabel-Vorschau) verdrahten
- [ ] **Turn-Loop mit `AWormGameMode` verbinden**: `UWormTurnStateMachine` im `AWormGameMode` instanziieren, `TurnStart`/`TurnEnd`-States ergänzen, Runden-Timer + Retreat-Timer an `UWormSchemeAsset` koppeln und automatischen Wechsel per `PossessNextWorm()` bei Schussabgabe/Zeitablauf auslösen
- [ ] **Fallschaden & Treffer-Feedback**: `PeakFallSpeed`-Tracking in `AWormCharacter` bei Landung gegen `FallDamageMultiplier` auswerten, `FWormKnockbackPayload` + `FWormStatusPayload` (z. B. Gift/Feuer) auf Würmer anwenden und Tod/Eliminierung aus der Team-Queue behandeln
- [ ] **Minimal-HUD (UMG)**: Einfaches Viewport-Widget für aktive Wurm-HP, Team-Anzeige, Runden-/Retreat-Timer, Windrichtung/-stärke, gewählte Waffe und Schusskraft-Balken

## P4 – Modding-Pipeline & Polish
- [ ] **Scheme- & Voicebank-Modding vervollständigen**: JSON-Loader für `UWormSchemeAsset` (`schemes[]`) und OGG/WAV-Voicebanks in `UWormModManagerSubsystem` ergänzen + mit `ExampleCommunityMod` (`scheme.hyper_cluster`) testen
- [ ] **Voxel-Materialien & Optik**: Erste `UWormVoxelMaterialAsset`-Instanzen (Erde, Fels, unzerstörbarer Kern) in `WormsBaseGame/Content/VoxelMaterials/` anlegen und Vertex-Colors/Material-IDs im Chunk-Mesher auswerten
