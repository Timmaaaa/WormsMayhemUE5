# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-06 · P0 complete (UE-5.8 Editor- + Game-Builds grün, Code-Graph-Hook aktiv) · Branch `main`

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
- [x] `build_ue5.ps1`: Default-EngineDir → `D:\Epic Games\UE_5.8\UE_5.8` (verschachtelter Launcher-Pfad); Error-Text „UE 5.8"
- [x] Headless-Build verifiziert: `build_ue5.ps1` → Result: Succeeded, Exit 0
- [x] Game-Target gebaut: `UnrealBuildTool WormsMayhem Win64 Development` → `Binaries/Win64/WormsMayhem.exe`
- [x] ~~StructUtils in Build.cs~~ — obsolet: Header lebt in CoreUObject, Plugin deprecated. Expliziter Entry würde nur Deprecation-Warning erzeugen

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