# Ã°Å¸Ââ€º WormsMayhem UE5

**Modular 3D Artillery & Destructible Voxel Game with Full Community Modding Support**

Built on Unreal Engine 5.8 with C++-first architecture, async voxel meshing, deterministic ballistics, and a JSON-driven mod system.

---

## Table of Contents

- [Features](#features)
- [Architecture](#architecture)
- [Project Structure](#project-structure)
- [Modules & Plugins](#modules--plugins)
- [Core Systems](#core-systems)
- [Getting Started](#getting-started)
- [Building](#building)
- [Running Tests](#running-tests)
- [Modding](#modding)
- [Configuration](#configuration)
- [Tech Stack](#tech-stack)

---

## Features

| System | Description |
|--------|-------------|
| **Voxel Terrain** | 16Ãƒâ€”16Ãƒâ€”16 SDF chunks with async Surface Nets meshing, spatial-hash world, spherical crater deformation |
| **Turn-Based Combat** | State-machine driven turn flow (`FGameplayTag` phases), team queue, pawn possession |
| **Deterministic Ballistics** | 1/120s fixed-substep projectile simulation with wind, collision traces, and modular payload effects |
| **Ninja Rope** | Analytic wrapping-pendulum solver with multi-bounce trace Ã¢â‚¬â€ no `UPhysicsConstraintComponent` |
| **Jetpack & Parachute** | Custom movement modes with fuel management and terminal-velocity physics |
| **Fall Damage** | Configurable safe-zone + excess-distance damage with death lifecycle |
| **Community Modding** | JSON manifest (`mod.json`) + `.pak` mounting via `FPakPlatformFile`, hot-loadable at runtime |

---

## Architecture

```
Ã¢â€Å’Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â
Ã¢â€â€š                   WormsMayhem                       Ã¢â€â€š
Ã¢â€â€š               (Game Entry Module)                   Ã¢â€â€š
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â¤
Ã¢â€â€š                   WormsCore                         Ã¢â€â€š
Ã¢â€â€š  Ã¢â€Å’Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â Ã¢â€Å’Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â Ã¢â€Å’Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â Ã¢â€Å’Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â Ã¢â€â€š
Ã¢â€â€š  Ã¢â€â€š  Voxel   Ã¢â€â€š Ã¢â€â€š   Turn   Ã¢â€â€š Ã¢â€â€š Weapons   Ã¢â€â€š Ã¢â€â€šMovementÃ¢â€â€š Ã¢â€â€š
Ã¢â€â€š  Ã¢â€â€š  Terrain Ã¢â€â€š Ã¢â€â€š  State   Ã¢â€â€š Ã¢â€â€š&BallisticsÃ¢â€â€š Ã¢â€â€š &Rope  Ã¢â€â€š Ã¢â€â€š
Ã¢â€â€š  Ã¢â€â€š  System  Ã¢â€â€š Ã¢â€â€š Machine  Ã¢â€â€š Ã¢â€â€š  System   Ã¢â€â€š Ã¢â€â€šSystem  Ã¢â€â€š Ã¢â€â€š
Ã¢â€â€š  Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Ëœ Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Ëœ Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Ëœ Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Ëœ Ã¢â€â€š
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Â¤
Ã¢â€â€š  Plugins: WormsBaseGame Ã¢â€â€š WormsModSDK               Ã¢â€â€š
Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€â‚¬Ã¢â€Ëœ
```

---

## Project Structure

```
WormsMayhemUE5/
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Source/
Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ WormsMayhem/          # Game entry module (target + startup)
Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ WormsCore/            # Core C++ logic
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Public/
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ GameMode/     # AWormGameMode Ã¢â‚¬â€ turn orchestration, possession
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Movement/     # AWormCharacter, UWormMovementComponent, UWormRopeComponent
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Turn/         # UWormTurnStateMachine, UWormTurnStateBase, IWormSimulationBlocker
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Voxel/        # UWormVoxelChunkComponent, AWormVoxelWorld, FWormChunkMesherTask
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ Weapons/      # UWormBallisticsComponent, AWormProjectileBase, payload effects
Ã¢â€â€š   Ã¢â€â€š   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ Private/
Ã¢â€â€š   Ã¢â€â€š       Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ Tests/        # Automation tests (Surface Nets mesher)
Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ WormsMayhem.Target.cs
Ã¢â€â€š   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ WormsMayhemEditor.Target.cs
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Plugins/
Ã¢â€â€š   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ WormsBaseGame/        # Default weapons, maps, schemes (reference mod)
Ã¢â€â€š   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ WormsModSDK/          # Community mod loader (JSON + .pak mounter)
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Mods/
Ã¢â€â€š   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ ExampleCommunityMod/  # Example mod with manifest + .pak
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Config/                   # Engine/project INI configs
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ Content/                  # UE assets (Blueprints, materials, etc.)
Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ build_ue5.ps1             # Headless build script
Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ WormsMayhem.uproject      # Project descriptor (EngineAssociation 5.8)
```

---

## Modules & Plugins

| Name | Type | Description |
|------|------|-------------|
| **WormsMayhem** | Runtime (Default) | Game entry point, game mode registration |
| **WormsCore** | Runtime (PreDefault) | All core gameplay C++ Ã¢â‚¬â€ voxel, turn, weapons, movement |
| **WormsBaseGame** | Plugin | Official base content (weapons, maps, schemes) Ã¢â‚¬â€ doubles as reference mod |
| **WormsModSDK** | Plugin | Runtime mod loader: scans `Mods/*/mod.json`, mounts `.pak` files |

---

## Core Systems

### Voxel Terrain (`Source/WormsCore/.../Voxel/`)

- **Chunk size:** 16Ãƒâ€”16Ãƒâ€”16 voxels, 25 cm per voxel (400 cm chunk edge)
- **SDF representation:** Float density field, threshold at 0.0 (negative = solid)
- **Meshing:** Surface Nets algorithm via `FWormChunkMesherTask` (`FNonAbandonableTask`)
  - Phase 1: One vertex per cell with sign-change edges
  - Phase 2: Edge-based quadÃ¢â€ â€™triangle connectivity with correct winding
- **Async pipeline:** Worker thread meshing Ã¢â€ â€™ `AsyncTask(GameThread)` Ã¢â€ â€™ `UDynamicMeshComponent`
- **Spatial hash:** `AWormVoxelWorld` maps `FIntVector` chunk indices to components
- **Crater deformation:** `ApplySphericalCrater()` with configurable radius and falloff

### Turn System (`Source/WormsCore/.../Turn/`)

- **State pattern:** `UWormTurnStateBase` with `FGameplayTag` phase identification
- **State machine:** `UWormTurnStateMachine` component with `TransitionState()` and `OnTurnPhaseChanged` delegate
- **Simulation blockers:** `IWormSimulationBlocker` interface Ã¢â‚¬â€ projectiles and explosions gate phase transitions
- **GameMode:** `AWormGameMode` manages team queues, pawn possession, turn timing via `UWormSchemeAsset`

### Ballistics & Weapons (`Source/WormsCore/.../Weapons/`)

- **Substep integration:** Fixed 1/120s timesteps for deterministic trajectories
- **Collision:** `LineTraceSingleByChannel` per substep, `FOnProjectileHit` delegate on impact
- **Payload system:** Modular effects via `FInstancedStruct` Ã¢â‚¬â€ `FWormCraterPayload`, `FWormKnockbackPayload`, `FWormClusterPayload`, `FWormStatusPayload`
- **Weapon definitions:** `UWormWeaponDefinition` data asset with wind influence, projectile class, payload array

### Movement (`Source/WormsCore/.../Movement/`)

- **Ninja Rope:** Multi-bounce wrap tracing + analytic pendulum constraint solver
  - Radial/tangential velocity decomposition with stiffness and damping
  - No physics constraint components Ã¢â‚¬â€ pure analytical solution
- **Jetpack:** Custom `MOVE_Custom` mode with upward thrust + fuel drain/recharge
- **Parachute:** Terminal velocity clamping with drag coefficient
- **Character:** Fall damage (300 unit safe zone), health/death lifecycle, weapon equip

---

## Getting Started

### Prerequisites

- **Unreal Engine 5.8** (installed via Epic Games Launcher)
- **Visual Studio 2022** with "Game development with C++" workload
- **Windows 10/11** (x64)

### Setup

1. Clone the repository:
   ```bash
   git clone https://github.com/Timmaaaa/WormsMayhemUE5.git
   cd WormsMayhemUE5
   ```

2. Right-click `WormsMayhem.uproject` Ã¢â€ â€™ **Generate Visual Studio project files**

3. Open `WormsMayhem.uproject` in the Unreal Editor

---

## Building

### From Command Line (PowerShell)

```powershell
# Using the included build script
.\build_ue5.ps1 -EngineDir "D:\Epic Games\UE_5.8\UE_5.8"

# Or specify configuration
.\build_ue5.ps1 -EngineDir "D:\Epic Games\UE_5.8\UE_5.8" -Configuration DebugGame
```

### From Visual Studio

Open `WormsMayhem.sln` (generated) and build the `WormsMayhemEditor` target.

---

## Running Tests

Three automation tests verify the Surface Nets mesher:

| Test | Path | Checks |
|------|------|--------|
| EmptyField | `Worms.Voxel.Mesher.SurfaceNets.EmptyField` | Empty density field Ã¢â€ â€™ 0 vertices, 0 triangles |
| SolidSphere | `Worms.Voxel.Mesher.SurfaceNets.SolidSphere` | Euler characteristic VÃ¢Ë†â€™E+F=2, outward normals, valid indices |
| FullySolid | `Worms.Voxel.Mesher.SurfaceNets.FullySolid` | Boundary triangles exist for fully-filled field |

Run from command line:

```powershell
& "D:\Epic Games\UE_5.8\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "WormsMayhem.uproject" `
  -ExecCmds="Automation RunTests Worms.Voxel.Mesher;Quit" `
  -unattended -nullrhi -nosplash -nosound -utf8output -log
```

Or run from the Editor: **Window Ã¢â€ â€™ Test Automation** Ã¢â€ â€™ filter `Worms.Voxel.Mesher`.

---

## Modding

### Creating a Mod

1. Create a folder under `Mods/`:
   ```
   Mods/MyMod/
   Ã¢â€Å“Ã¢â€â‚¬Ã¢â€â‚¬ mod.json          # Mod manifest
   Ã¢â€â€Ã¢â€â‚¬Ã¢â€â‚¬ MyMod.pak         # Content package (optional)
   ```

2. Define `mod.json`:
   ```json
   {
     "modId": "author.my_mod",
     "displayName": "My Awesome Mod",
     "version": "1.0.0",
     "author": "YourName",
     "loadOrder": 100,
     "schemes": [
       {
         "schemeId": "scheme.my_scheme",
         "displayName": "My Game Scheme",
         "turnTimeSeconds": 45.0,
         "gravityScale": 1.0
       }
     ],
     "weapons": [
       {
         "weaponId": "weapon.my_bazooka",
         "displayName": "My Bazooka",
         "baseWeaponAsset": "/WormsBaseGame/Weapons/DA_Base.DA_Base",
         "windInfluence": 0.5,
         "payloadOverrides": {
           "craterRadius": 300.0
         }
       }
     ]
   }
   ```

3. The `WormsModSDK` plugin automatically:
   - Scans `Mods/*/mod.json` at startup
   - Mounts `.pak` files via `FPakPlatformFile`
   - Registers schemes and weapons into the asset registry

### Mod Structure

| Field | Type | Description |
|-------|------|-------------|
| `modId` | string | Unique identifier (e.g., `author.mod_name`) |
| `displayName` | string | Human-readable mod name |
| `version` | semver | Version string |
| `author` | string | Creator name |
| `loadOrder` | int | Higher = loaded later (allows overrides) |
| `schemes` | array | Game scheme overrides (turn time, gravity, etc.) |
| `weapons` | array | Weapon definitions with payload overrides |

---

## Configuration

Key configuration files:

| File | Purpose |
|------|---------|
| `Config/DefaultGame.ini` | Project settings, mod directories |
| `Config/DefaultEngine.ini` | Engine overrides, renderer settings |
| `Config/DefaultInput.ini` | Input mappings |

### Voxel Constants

Defined in `WormsVoxel` namespace (`WormVoxelChunkComponent.h`):

```cpp
namespace WormsVoxel {
    constexpr int32 ChunkSize = 16;           // 16Ãƒâ€”16Ãƒâ€”16 voxels per chunk
    constexpr float VoxelSize = 25.0f;         // 25 cm per voxel
    constexpr float DensitySolidThreshold = 0.0f; // SDF threshold
}
```

---

## Tech Stack

| Technology | Version | Purpose |
|------------|---------|---------|
| Unreal Engine | 5.8 | Game framework, rendering, physics |
| C++ | C++20 | Core gameplay logic |
| Blueprints | Ã¢â‚¬â€ | Content creation, scripting glue |
| UnrealBuildTool | 5.8 | Build system |
| GeometryCore / DynamicMesh | Ã¢â‚¬â€ | Voxel mesh generation |
| StructUtils (CoreUObject) | Ã¢â‚¬â€ | `FInstancedStruct` payload system |
| GameplayTags | Ã¢â‚¬â€ | Turn phase identification |

---

## Ã°Å¸Â¤â€“ Local AI-Assisted Development

**WormsMayhemUE5** is developed using a 100% local, agentic C++ workflow Ã¢â‚¬â€ combining **Qwen Code CLI** with a self-hosted **Qwen4-35B-A3B** Mixture-of-Experts (MoE) model running via `llama.cpp`, backed by an automated headless Unreal Engine build loop.

### Hardware

| Component | Specification |
|-----------|---------------|
| **Laptop** | AORUS ELITE 16 |
| **CPU** | Intel Core Ultra 9 275HX (24 cores: 8P + 16E) |
| **GPU** | NVIDIA GeForce RTX 5070 Laptop (8 GB GDDR7) |
| **RAM** | 32 GB DDR5-5600 |
| **Storage** | Gen4 NVMe SSD |
| **OS** | Windows 11 Pro 26H2 |

### Inference Architecture

- **Model:** `Qwen4-35B-A3B` (`UD-Q4_K_M` quantization)
- **Architecture:** 3:1 hybrid layout Ã¢â‚¬â€ 30 linear Gated-DeltaNet layers + 10 Sparse Attention layers for long context with minimal KV-cache VRAM growth
- **Throughput:** ~50Ã¢â‚¬â€œ53 tokens/s sustained

**Memory & Throughput Tuning (`llama-server`):**

- **WDDM VRAM Cliff Avoidance:** Tuned to stay strictly below Windows 11's ~7,770 MiB VRAM paging threshold (browsers pinned to Intel iGPU) to prevent PCIe system-memory fallback
- **Hybrid Offloading:** 36Ã¢â‚¬â€œ38 MoE layers placed in DDR5 RAM (`-ncmoe`) while the ~11.5 GB Engram table is memory-mapped on NVMe SSD (`--load-mode mmap --lazy-mode on`)
- **Acceleration:** Flash Attention (`-fa on`), quantized KV-cache (`-ctk q8_0 -ctv q4_0`), Multi-Token Prediction speculative decoding (`--spec-type draft-mtp`)

### Server Profiles

| Profile | Context Window | Gen Speed | Peak VRAM | Use Case |
|---------|:-:|:-:|:-:|------|
| **`Max64K`** *(default)* | 64K | ~52.5 t/s | ~7.22 GB | Standard headless C++ scaffolding & refactoring |
| **`Max128K`** | 128K | ~50.5 t/s | ~7.39 GB | Large cross-module architecture & header passes |
| **`EditorSafe64K`** | 64K | ~49.5 t/s | ~6.25 GB | Running alongside Unreal Editor (Lumen, Nanite & VSM disabled) |

### Agentic CLI Workflow

- **CLI:** `@qwen-code/qwen-code` pointed at the local OpenAI-compatible endpoint (`http://127.0.0.1:8080/v1`)
- **Project rules:** Architecture conventions defined in [`QWEN.md`](QWEN.md) Ã¢â‚¬â€ engine version, module structure, coding standards
- **Dynamic reasoning modes:**
  - `qwen4-fast` (`enable_thinking: false`) Ã¢â‚¬â€ maximum throughput for boilerplate, headers, and multi-file C++ generation
  - `qwen4-think` (`enable_thinking: true`) Ã¢â‚¬â€ deep chain-of-thought for async voxel meshing, ballistics, rope physics, and UBT linker errors
- **Headless build loop:** `build_ue5.ps1` invokes `UnrealBuildTool.exe` directly, letting the agent compile C++ and resolve diagnostics without launching the UE5 Editor
- **Context hygiene:** Header-first reading across modules, incremental git commits per subsystem, regular context resets

---

## License

This project is private and not yet licensed for public use.

---

## Contributing

This is currently a solo project. Check back for contribution guidelines as the project evolves.

---

<p align="center">
  <em>Built with Ã°Å¸Ââ€º and Ã°Å¸â€™Â¥ Ã¢â‚¬â€ WormsMayhem UE5</em><br>
  <em>Developed locally with Qwen4-35B-A3B + Qwen Code CLI on an AORUS ELITE 16</em>
</p>

## ðŸ—ºï¸ Entwicklungs-Roadmap (Alpha & Beta)

Den vollstÃ¤ndigen, nach Wichtigkeit und Schwierigkeit priorisierten Entwicklungsplan bis zum **Alpha-** und **Beta-Release** findest du in **[`ROADMAP.md`](ROADMAP.md)** (aktueller Tagesfortschritt in [`CURRENT_STATE_AND_TODOs.md`](CURRENT_STATE_AND_TODOs.md)):

- **Phase 1 (Playable Pre-Alpha):** Greybox-Visuals, EnhancedInput-Assets, HauptmenÃ¼, Settings, In-Game **Bug-Report-Funktion** & **Stream-Modus**
- **Phase 2 (Combat & Levels):** KI-Gegner, Sudden Death, zerstÃ¶rbare Props & **3 fertige Themen-Levels**
- **Phase 3 (Alpha Release):** **Meta-Progression** (Perks, Properties, Waffen-Upgrades) & freischaltbare **Cosmetics** (Hats, Grabsteine, Voicebanks)
- **Phase 4 (Creator & OpenWorld):** **In-Game Map-Creator** + **OpenWorld-Spielmodus** mit gegnerischen Forts und Proximity-Missionen
- **Phase 5 (Beta Release):** Vollständiger Online-Multiplayer (Steam/EOS/LAN, Lobbys, Koop/Hybrid, Taunt-Voicebanks, Killcam, Anti-Cheat), Performance-Hardening & Balancing