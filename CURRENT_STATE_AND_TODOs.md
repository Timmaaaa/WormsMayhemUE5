# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-06 · Commit `7a4bc04` (docs: add comprehensive README) · Branch `main`

## Current State

### UE-5.8-Projektkonfiguration
- `.uproject`: EngineAssociation `5.8` ✓. Plugins: GeometryScripting, GeometryProcessing, WormsBaseGame, WormsModSDK
- `Source/WormsMayhem.Target.cs` + `WormsMayhemEditor.Target.cs`: `BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8` ✓
- QWEN.md veraltet: nennt weiterhin UE 5.5 / `BuildSettingsVersion.V5` / `Unreal5_5`
- `build_ue5.ps1`: Default-EngineDir `D:\Epic Games\UE_5.5` — Pfad existiert nicht. UE 5.8 liegt unter `D:\Epic Games\UE_5.8`
- StructUtils: Include `StructUtils/InstancedStruct.h` in `WormWeaponDefinition.h:5` + `WormPayloadEffect.h:5`. Kein Dependency-Eintrag in `WormsCore.Build.cs`. Löst über Default-Plugin auf, kompiliert
- `Binaries/Win64`: nur Editor-DLLs (`UnrealEditor-WormsCore.dll`, `UnrealEditor-WormsMayhem.dll`, 06.12. 02:05). Game-Target-Build nicht nachgewiesen
- `Config/DefaultEngine.ini`: nur AndroidFileServer-Eintrag. Kein GlobalDefaultGameMode, keine Default-Map

### Module
- **WormsMayhem**: Mini-Modul (`.h`/`.cpp`/`Build.cs`, Dependency WormsCore). Keine Game-Logik
- **WormsCore/Voxel**: `AWormVoxelWorld` (Spatial-Hash, `InitializeWorld`-Callback, `ApplySphericalCrater`), `UWormVoxelChunkComponent` (16³ SDF auf DynamicMesh, `RebuildMeshSync`), `FWormChunkMesherTask` (async), `UWormVoxelMaterialAsset`. Automation-Tests `Worms.Voxel.Mesher.*`. Fehlt: Insel-Generator, Chunk-Kollision (kein Collision-/BodyInstance-Setup gefunden)
- **WormsCore/Turn**: `UWormTurnStateBase`, `UWormTurnStateMachine`, `UWormSchemeAsset`, `IWormSimulationBlocker`. Fehlt: konkrete States — keine abgeleitete Klasse vorhanden
- **WormsCore/Movement**: `AWormCharacter` (Health/TeamIndex/EquipWeapon), `UWormMovementComponent` (`CMOVE_NinjaRope`=100, Jetpack, Parachute, `PhysCustom`), `UWormRopeComponent` (`FireRope`, Multi-Bounce-Trace, `WrapPoints`, Pendel-Constraint). Fehlt: Camera/Aim — null Code im Modul
- **WormsCore/Weapons**: `FWormPayloadEffect` + Substructs Crater/Knockback/Cluster/Status via `FInstancedStruct`, `UWormWeaponDefinition`, `UWormBallisticsComponent` (`SubstepDeltaTime = 1/120s`), `AWormWeaponToolBase`, `AWormProjectileBase`. Fehlt: Weapon-DAs (Content leer)
- **WormsCore/GameMode**: `AWormGameMode` (Team-Queues, `PossessNextWorm`, Wind, ActiveScheme, Delegates, TurnStates-Array). Nicht in Config verdrahtet
- **WormsModSDK**: `UWormModManagerSubsystem` (scannt `Mods/*/mod.json`, mountet `.pak` via `FPakPlatformFile` + AssetManager), `FWormModManifest`. Build.cs: PakFile/Json/JsonUtilities/AssetRegistry/WormsCore ✓
- **WormsBaseGame**: Content-only-Plugin (kein C++-Modul). `Content/{Maps,Schemes,VoxelMaterials,Weapons}` alle leer
- **Mods/ExampleCommunityMod**: `mod.json` valide (Scheme `scheme.hyper_cluster`, Waffe `weapon.mega_cluster_bomb`), `ExampleMod.pak`, `TestAsset.txt`. Referenz `/WormsBaseGame/Weapons/DA_Weapon_ClusterBomb` dangling
- **Content/**: leer (nur `Collections`, `Developers`). Keine Map, keine Assets

## P0 – Immediate Next Steps
Ziel: erster fehlerfreier UE-5.8-Headless-Build.
- [ ] `build_ue5.ps1`: Default-EngineDir → `D:\Epic Games\UE_5.8`; Error-Text „UE 5.5" korrigieren
- [ ] Headless-Build verifizieren: `powershell -ExecutionPolicy Bypass -File build_ue5.ps1` → Exit 0
- [ ] Game-Target bauen: `UnrealBuildTool WormsMayhem Win64 Development -Project="WormsMayhem.uproject"` (bisher nur Editor-DLLs)
- [ ] `WormsCore.Build.cs`: `"StructUtils"` explizit in `PublicDependencyModuleNames` ergänzen

## P1 – Core Prototype
- [ ] Test-Map `Content/Maps/TestIsland.umap` anlegen + PlayerStart
- [ ] `AWormGameMode` als GlobalDefaultGameMode + EditorStartupMap in `DefaultEngine.ini` setzen
- [ ] Prozedurale Voxel-Testinsel: `AWormVoxelWorld::InitializeWorld`-Callback mit SDF-Generator füllen (Generator existiert nicht)
- [ ] Chunk-Kollision einrichten (DynamicMesh → Collision), damit Character/Projektile landen
- [ ] `AWormCharacter`-Spawn + Possess
- [ ] Kamera-Wechsel 3rd-Person ↔ Aim: kompletter Neubau (SpringArm + Camera-Code fehlt gänzlich)
- [ ] Bazooka-Krater-Test: `UWormWeaponDefinition`-DA + Projectile → `ApplySphericalCrater`

## P2 – Vertical Slice
- [ ] Ninja-Seil-Wrapping an Voxel-Kratern: `TraceAndWrapRope` gegen Krater-Geometrie testen (setzt P1-Kollision voraus)
- [ ] Hot-Seat-Turn-Loop: konkrete `UWormTurnStateBase`-Ableitungen (Aim/Retreat/PostActionResolve) in der StateMachine registrieren
- [ ] 6–8 Waffen: `UWormWeaponDefinition`-DAs mit `FInstancedStruct`-Payloads (Typen Crater/Knockback/Cluster/Status schon da)
- [ ] Mod-Loading via ExampleCommunityMod: `DA_Weapon_ClusterBomb` in WormsBaseGame anlegen (Referenz dangling), `.pak`-Mount + Payload-Override runtime-verifizieren
- [ ] Automation-Tests ausbauen (Vorlage: `Worms.Voxel.Mesher.*`)