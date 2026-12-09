# 🐛 WormsMayhem UE5

**Modular 3D Artillery & Destructible Voxel Game with Full Community Modding Support**

Built on Unreal Engine 5.8 with C++-first architecture, async voxel meshing, deterministic ballistics, and a JSON/PAK-driven mod system.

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
- [Local AI-Assisted Development](#-local-ai-assisted-development)
- [Development Roadmap (Alpha & Beta)](#%EF%B8%8F-development-roadmap-alpha--beta)

---

## Features

| System | Description |
|--------|-------------|
| **Voxel Terrain & Materials** | 16×16×16 SDF chunks with async Surface Nets meshing, spatial-hash world, layered VertexColor materials (`Grass`, `Dirt`, `Rock`, `Bedrock`), and spherical crater deformation |
| **Turn-Based Combat & World** | State-machine driven turn flow (`TurnStart`, `Aim`, `Retreat`, `PostActionResolve`, `TurnEnd`), team queues, Sudden Death rising water, airdrop crates, and pawn possession |
| **Deterministic Ballistics** | 1/120s fixed-substep projectile simulation with wind, visible 3D trajectory arc, collision traces, and runtime-hydrated `FInstancedStruct` payload effects |
| **Ninja Rope & Movement** | Analytic wrapping-pendulum solver with multi-bounce trace and material attach rules (`CMOVE_NinjaRope`, `CMOVE_Jetpack`, `CMOVE_Parachute`) — no `UPhysicsConstraintComponent` |
| **Fall Damage & Statuses** | Peak-fall-speed tracking with safe-zone threshold, knockback impulses, status DoTs, and elimination lifecycle |
| **UI, Settings & Bug Reporter** | Delegate-driven C++ UMG HUD (`UWormHUDWidget`), persistent graphics/VRAM & audio settings, and built-in diagnostic bug-report capture |
| **Community Modding** | JSON manifest (`mod.json`), scheme/weapon payload overrides, runtime `.wav` voicebanks, and `.pak` mounting via `FPakPlatformFile` |

---

## Architecture

```text
┌─────────────────────────────────────────────────────┐
│                   WormsMayhem                       │
│               (Game Entry Module)                   │
├─────────────────────────────────────────────────────┤
│                   WormsCore                         │
│  ┌──────────┐ ┌──────────┐ ┌───────────┐ ┌────────┐ │
│  │  Voxel   │ │   Turn   │ │  Weapons  │ │Movement│ │
│  │ Terrain  │ │  State   │ │&Ballistics│ │ & Rope │ │
│  │  System  │ │ Machine  │ │  System   │ │ System │ │
│  └──────────┘ └──────────┘ └───────────┘ └────────┘ │
│  ┌───────────────────────┐ ┌──────────────────────┐ │
│  │  GameMode & World     │ │ UI, Settings &       │ │
│  │ (Queues/Water/Crates) │ │ BugReport Systems    │ │
│  └───────────────────────┘ └──────────────────────┘ │
├─────────────────────────────────────────────────────┤
│  Plugins: WormsBaseGame │ WormsModSDK               │
└─────────────────────────────────────────────────────┘
```

---

## Project Structure

```text
WormsMayhemUE5/
├── Config/                     # Engine, game & EnhancedInput INI configurations
├── Content/
│   ├── Input/                  # UInputActions, IMC_WormDefault & DA_WormInputConfig
│   ├── Maps/                   # TestIsland & playable levels
│   ├── Materials/              # VertexColor voxel & water materials
│   ├── UI/                     # UMG HUD & menu widgets
│   └── Weapons/                # Weapon DataAssets (Bazooka, Grenade, ClusterBomb, etc.)
├── Docs/
│   └── AI_Prompts/             # Architecture & scaffolding prompts
├── Mods/
│   └── ExampleCommunityMod/    # Reference community mod (mod.json, Audio/, .pak)
├── Plugins/
│   ├── WormsBaseGame/          # Official base content (Maps, Schemes, VoxelMaterials, Weapons)
│   └── WormsModSDK/            # Runtime mod loader & automation tests (Public/, Private/Tests/)
├── Source/
│   ├── WormsCore/              # Core C++ gameplay module (Public/ & Private/)
│   │   ├── BugReport/          # In-game diagnostic & bug-report capture
│   │   ├── GameMode/           # AWormGameMode — turn queues, Sudden Death, camera blends
│   │   ├── Movement/           # AWormCharacter, UWormMovementComponent, UWormRopeComponent
│   │   ├── Settings/           # Graphics/VRAM presets, audio & input user settings
│   │   ├── Turn/               # UWormTurnStateMachine & TurnStart/Aim/Retreat/Resolve/End
│   │   ├── UI/                 # UWormHUDWidget & menu base widgets
│   │   ├── Voxel/              # AWormVoxelWorld, 16³ SDF chunks & async Surface Nets mesher
│   │   ├── Weapons/            # 1/120s ballistics, projectiles & FInstancedStruct payloads
│   │   ├── World/              # Rising water plane, airdrop crates & world hazards
│   │   └── Private/Tests/      # Headless UE5 automation tests (Worms.*)
│   ├── WormsMayhem/            # Game entry module (Public/ & Private/)
│   ├── WormsMayhem.Target.cs
│   └── WormsMayhemEditor.Target.cs
├── Tools/
│   ├── CodeGraphMCP/           # Zero-VRAM Python MCP server for 2-hop C++ impact queries
│   └── Scripts/                # Headless UE5 Python asset, map, input & HUD generators
├── build_ue5.ps1               # Headless UnrealBuildTool build script
├── CURRENT_STATE_AND_TODOs.md  # Active implementation state & immediate task queue
├── ROADMAP.md                  # Prioritized Pre-Alpha -> Alpha -> Beta development plan
├── QWEN.md                     # Architecture & coding conventions for Qwen Code CLI
└── WormsMayhem.uproject        # Project descriptor (EngineAssociation 5.8)
```

---

## Modules & Plugins

| Name | Type | Description |
|------|------|-------------|
| **WormsMayhem** | Runtime (Default) | Game entry point and module registration |
| **WormsCore** | Runtime (PreDefault) | Core gameplay C++ — voxel, turn state machine, weapons, movement, GameMode, world hazards, UI, settings & bug reporting |
| **WormsBaseGame** | Plugin | Official base content (voxel materials, HUD blueprint, weapons, maps, schemes) |
| **WormsModSDK** | Plugin | Runtime mod loader: scans `Mods/*/mod.json`, applies overrides, loads `.wav` voicebanks, mounts `.pak` files |

---

## Core Systems

### Voxel Terrain (`Source/WormsCore/.../Voxel/`)

- **Chunk size:** 16×16×16 voxels, 25 cm per voxel (400 cm chunk edge)
- **SDF representation:** Float density field, threshold at `0.0` (negative = solid) with per-voxel material IDs (`Grass`, `Dirt`, `Rock`, `Bedrock`)
- **Meshing:** Surface Nets algorithm via `FWormChunkMesherTask` (`FNonAbandonableTask`)
  - Phase 1: One vertex per cell with sign-change edges + vertex color assignment
  - Phase 2: Edge-based quad→triangle connectivity with outward normals
- **Async pipeline:** Worker thread meshing → `AsyncTask(GameThread)` → `UDynamicMeshComponent`
- **Spatial hash:** `AWormVoxelWorld` maps `FIntVector` chunk indices to components
- **Crater deformation:** `ApplySphericalCrater()` with configurable radius, falloff, and material `BlastResistance`

### Turn System, GameMode & World (`Source/WormsCore/.../Turn/`, `GameMode/`, `World/`)

- **State pattern:** `UWormTurnStateBase` with native `FGameplayTag` phase identification (`TurnStart`, `Aim`, `Retreat`, `PostActionResolve`, `TurnEnd`)
- **State machine:** `UWormTurnStateMachine` component with `TransitionState()` and `OnTurnPhaseChanged` delegate
- **Simulation blockers:** `IWormSimulationBlocker` interface — projectiles, explosions, falling crates, and airborne/knocked-back worms gate phase transitions
- **GameMode & World:** `AWormGameMode` manages team queues, pawn possession, smooth camera transitions (`SetViewTargetWithBlend`), projectile follow-cam, Sudden Death water rise, and airdrop crate spawns via `UWormSchemeAsset`

### Ballistics & Weapons (`Source/WormsCore/.../Weapons/`)

- **Substep integration:** Fixed 1/120s timesteps for deterministic trajectories and standalone 3D aim preview (`PredictTrajectory`)
- **Collision:** `LineTraceSingleByChannel` per substep, `FOnProjectileHit` delegate on impact
- **Payload system:** Modular effects via `FInstancedStruct` (`FWormCraterPayload`, `FWormKnockbackPayload`, `FWormClusterPayload`, `FWormStatusPayload`) hydrated at runtime via `UWormPayloadRegistry`
- **Weapon definitions:** `UWormWeaponDefinition` data assets with wind influence, ammo limits, projectile class, `DefaultPayloadName`, and payload array

### Movement (`Source/WormsCore/.../Movement/`)

- **Ninja Rope:** Multi-bounce wrap tracing (respecting material `bAllowRopeAttach`) + analytic pendulum constraint solver
  - Radial/tangential velocity decomposition with stiffness and damping
  - No physics constraint components — pure analytical solution
- **Jetpack:** Custom `MOVE_Custom` mode with upward thrust + fuel drain/recharge
- **Parachute:** Terminal velocity clamping with drag coefficient
- **Character:** EnhancedInput bindings (`UWormInputConfig`), peak-fall-speed damage tracking, knockback & status DoT handling, health/death lifecycle, weapon equip

### UI, Settings & Bug Reporter (`Source/WormsCore/.../UI/`, `Settings/`, `BugReport/`)

- **HUD:** `UWormHUDWidget` binds strictly to `AWormGameMode`, `UWormTurnStateMachine`, and active `AWormCharacter` delegates (zero tick polling)
- **Settings:** Persistent graphics/VRAM presets, audio channel levels, and input/streamer options
- **Bug Reporter:** Captures viewport screenshot, `WormsMayhem.log`, active map/turn/mod metadata, and user notes into a diagnostic bundle

---

## Getting Started

### Prerequisites

- **Unreal Engine 5.8** (installed via Epic Games Launcher)
- **Visual Studio 2022** with "Game development with C++" workload
- **Windows 10/11** (x64)

### Setup

1. Clone the repository:
   ```bash
   git clone [https://github.com/Timmaaaa/WormsMayhemUE5.git](https://github.com/Timmaaaa/WormsMayhemUE5.git)
   cd WormsMayhemUE5
   ```

2. Right-click `WormsMayhem.uproject` → **Generate Visual Studio project files**

3. Open `WormsMayhem.uproject` in the Unreal Editor or run headless builds/tests via CLI.

---

## Building

### From Command Line (PowerShell)

```powershell
# Using the included headless build script
.\build_ue5.ps1 -EngineDir "D:\Epic Games\UE_5.8\UE_5.8"

# Or specify configuration
.\build_ue5.ps1 -EngineDir "D:\Epic Games\UE_5.8\UE_5.8" -Configuration DebugGame
```

### From Visual Studio

Open `WormsMayhem.sln` (generated) and build the `WormsMayhemEditor` or `WormsMayhem` target.

---

## Running Tests

Headless UE5 automation tests verify voxel meshing, island generation, ninja-rope wrapping, turn state transitions, runtime weapon payloads, HUD delegates, and mod/voicebank loading:

| Suite | Scope |
|-------|-------|
| `Worms.Voxel.*` | Surface Nets (`EmptyField`, `SolidSphere`, `FullySolid`), island density signs, world initialization |
| `Worms.Movement.*` | Ninja-rope crater edge wrapping, fall damage & simulation blocker behavior |
| `Worms.Turn.*` | Turn state machine transitions, Sudden Death water rise, GameMode full turn cycle |
| `Worms.Weapons.*` | Payload registry, runtime DA payload population, ammo/skip-turn, knockback/status execution |
| `Worms.World.*` | Airdrop crate physics, simulation blocking & pickup effects |
| `Worms.UI.*` | Delegate-driven `UWormHUDWidget` synchronization |
| `Worms.Mods.*` | JSON payload overrides, scheme safe-clamping, runtime `.wav` voicebanks, `.pak` mounting |

Run all project tests from the command line:

```powershell
& "D:\Epic Games\UE_5.8\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" `
  "WormsMayhem.uproject" `
  -ExecCmds="Automation RunTests Worms;Quit" `
  -unattended -nullrhi -nosplash -nosound -utf8output -log
```

Or run from the Editor: **Window → Test Automation** → filter `Worms`.

---

## Modding

### Creating a Mod

1. Create a folder under `Mods/`:
   ```text
   Mods/MyMod/
   ├── mod.json          # Mod manifest
   ├── Audio/            # Optional .wav voicebank files
   └── MyMod.pak         # Optional cooked content package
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
   - Scans `Mods/*/mod.json` at startup sorted by `loadOrder`
   - Mounts `.pak` files via `FPakPlatformFile`
   - Registers custom schemes, weapon payload overrides, and procedural `.wav` voicebanks

### Mod Manifest Fields

| Field | Type | Description |
|-------|------|-------------|
| `modId` | string | Unique identifier (e.g., `author.mod_name`) |
| `displayName` | string | Human-readable mod name |
| `version` | semver | Version string |
| `author` | string | Creator name |
| `loadOrder` | int | Higher = loaded later (allows overrides) |
| `schemes` | array | Game scheme definitions with safe parameter clamping |
| `weapons` | array | Weapon definitions with `FInstancedStruct` payload overrides |
| `voicebanks` | array | Custom event-mapped `.wav` voice lines (`TurnStart`, `Fire`, `Hurt`, `Victory`) |

---

## Configuration

Key configuration files:

| File | Purpose |
|------|---------|
| `Config/DefaultGame.ini` | Project settings, mod directories |
| `Config/DefaultEngine.ini` | Default GameMode, startup map, renderer settings |
| `Config/DefaultInput.ini` | EnhancedInput mappings |

### Voxel Constants

Defined in `WormsVoxel` namespace (`WormVoxelChunkComponent.h`):

```cpp
namespace WormsVoxel {
    constexpr int32 ChunkSize = 16;              // 16×16×16 voxels per chunk
    constexpr float VoxelSize = 25.0f;           // 25 cm per voxel
    constexpr float DensitySolidThreshold = 0.0f; // SDF threshold
}
```

---

## Tech Stack

| Technology | Version | Purpose |
|------------|---------|---------|
| Unreal Engine | 5.8 | Game framework, rendering, physics |
| C++ | C++20 | Core gameplay logic |
| Blueprints / UMG | — | Content creation, HUD layout, scripting hooks |
| UnrealBuildTool | 5.8 | Headless build system |
| GeometryCore / DynamicMesh | — | Async Surface Nets voxel mesh generation |
| StructUtils (CoreUObject) | — | Polymorphic `FInstancedStruct` payload system |
| GameplayTags | — | Native turn phase & status identification |
| EnhancedInput | — | Action-driven character, rope & weapon controls |

---

## 🤖 Local AI-Assisted Development

**WormsMayhemUE5** is developed using a 100% local, agentic C++ workflow — combining **Qwen Code CLI** with a self-hosted **Qwen4-35B-A3B** Mixture-of-Experts (MoE) model running via `llama.cpp`, backed by a zero-VRAM C++ Code Graph MCP server and an automated headless Unreal Engine build/test loop.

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
- **Architecture:** 3:1 hybrid layout — 30 linear Gated-DeltaNet layers + 10 Sparse Attention layers for long context with minimal KV-cache VRAM growth
- **Throughput:** ~50–53 tokens/s sustained

**Memory & Throughput Tuning (`llama-server`):**

- **WDDM VRAM Cliff Avoidance:** Tuned to stay strictly below Windows 11's ~7,770 MiB VRAM paging threshold (browsers pinned to Intel iGPU) to prevent PCIe system-memory fallback
- **Hybrid Offloading:** 36–38 MoE layers placed in DDR5 RAM (`-ncmoe`) while the ~11.5 GB Engram table is memory-mapped on NVMe SSD (`--load-mode mmap --lazy-mode on`)
- **Acceleration:** Flash Attention (`-fa on`), quantized KV-cache (`-ctk q8_0 -ctv q4_0`), Multi-Token Prediction speculative decoding (`--spec-type draft-mtp`)

### Server Profiles

| Profile | Context Window | Gen Speed | Peak VRAM | Use Case |
|---------|:-:|:-:|:-:|------|
| **`Max64K`** *(default)* | 64K | ~52.5 t/s | ~7.22 GB | Standard headless C++ scaffolding & refactoring |
| **`Max128K`** | 128K | ~50.5 t/s | ~7.39 GB | Large cross-module architecture & header passes |
| **`EditorSafe64K`** | 64K | ~49.5 t/s | ~6.25 GB | Running alongside Unreal Editor (Lumen, Nanite & VSM disabled) |

### Agentic CLI Workflow

- **CLI:** `@qwen-code/qwen-code` pointed at the local OpenAI-compatible endpoint (`http://127.0.0.1:8080/v1`)
- **Code Graph MCP (`worms-graph`):** Zero-VRAM Python stdio MCP server indexing UE5 macros, interfaces, and `FInstancedStruct` payloads for 2-hop impact queries
- **Project rules:** Architecture conventions defined in [`QWEN.md`](QWEN.md) — engine version, module structure, coding standards, and living state sync
- **Dynamic reasoning modes:**
  - `qwen4-fast` (`enable_thinking: false`) — maximum throughput for boilerplate, headers, and multi-file C++ generation
  - `qwen4-think` (`enable_thinking: true`) — deep chain-of-thought for async voxel meshing, ballistics, rope physics, and UBT linker errors
- **Headless build & test loop:** `build_ue5.ps1` and `UnrealEditor-Cmd.exe` let the agent compile C++ and run automation suites without launching the UE5 Editor

---

## 🗺️ Development Roadmap (Alpha & Beta)

The complete development plan prioritized by importance and technical complexity through **Alpha** and **Beta** release is tracked in **[`ROADMAP.md`](ROADMAP.md)** (with daily engineering status in [`CURRENT_STATE_AND_TODOs.md`](CURRENT_STATE_AND_TODOs.md)):

- **Phase 1 (Playable Pre-Alpha):** Greybox visuals, EnhancedInput assets, Main Menu, Settings, In-Game **Bug-Report Tool** & **Streamer Mode**
- **Phase 2 (Combat & Levels):** AI bots, Sudden Death, destructible props & **3 themed playable levels**
- **Phase 3 (Alpha Release):** **Meta-Progression** (perks, worm properties, weapon upgrades) & unlockable **Cosmetics** (hats, gravestones, voicebanks)
- **Phase 4 (Creator & OpenWorld):** **In-Game Map-Creator** + **OpenWorld Mode** featuring enemy forts and proximity-triggered battle missions
- **Phase 5 (Beta Release):** Full Online Multiplayer (Steam/EOS/LAN, lobbies, co-op/hybrid, taunt voicebanks, killcam, anti-cheat), performance hardening & balancing

---

## License

This project is private and not yet licensed for public use.

---

## Contributing

This is currently a solo project. Check back for contribution guidelines as the project evolves.

---

<p align="center">
  <em>Built with 🐛 and 💥 — WormsMayhem UE5</em><br>
  <em>Developed locally with Qwen4-35B-A3B + Qwen Code CLI on an AORUS ELITE 16</em>
</p>