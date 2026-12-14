# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-14 · **P1.1–P1.6 Beta-UI: Hauptmenü** · Build Exit 0 · 105/105 Tests (inkl. `Worms.UI.MainMenuParameterTransfer`, `Worms.UI.IntegrationMainMenuFlow`) · Branch `main`

## Current State

## Projekt-Setup & Architektur (Kompakt)
- **Engine & Build:** Unreal Engine 5.9 (`BuildSettingsVersion.V8`, `Unreal5_9`), `.\build_ue5.cmd` → `WormsMayhem.exe` (`Win64 Development/Shipping`), DefaultMap `/Game/Maps/MainMenu.MainMenu`
- **Module & Plugins:** `WormsMayhem` (Entry), `WormsCore` (C++ Kern), `WormsBaseGame` (Base-Content), `WormsModSDK` (JSON + `.pak` Loader)
- **Core-Subsysteme:**
  - `Voxel`: `AWormVoxelWorld` + `UWormVoxelChunkComponent` (16³ SDF, async Surface Nets Mesher, 100% zerstörbar ohne Bedrock)
  - `Turn & GameModes`: `UWormTurnStateMachine` (6 States inkl. `RealTimeBattle`), `AWormGameMode` (Turn/2D/RealTime), `AWormOpenWorldGameMode`
  - `Movement & Weapons`: `AWormCharacter` (Runtime-IMC-Sanitizer, Rope/Jetpack/Parachute), `UWormBallisticsComponent` (`1/120s` Substeps), `UWormPayloadRegistry` (`FInstancedStruct`)
  - `UI, Meta & Online`: `UWormMainMenuWidget` (7 Sub-Panels), `UWormHUDWidget` (Delegate-UI), `UWormProgressionSubsystem`, `AWormLobbySubsystem`, `UWormChatSubsystem`

### Module & Assets
- **WormsCore/Voxel**: `AWormVoxelWorld` (Spatial-Hash, Material-Registry), `UWormVoxelChunkComponent` (16³ SDF, Material-IDs), `FWormChunkMesherTask` (async, Vertex-Colors), `WormsIsland::EvalIslandDensity` + `EvalIslandMaterialId`
- **WormsCore/Turn**: `UWormTurnStateMachine`, States: `TurnStart`, `Aim` (`PlayerControl`), `Retreat`, `PostActionResolve`, `TurnEnd` — PhaseTag via Native Gameplay Tags (`WormsCoreTags.h`), Init in Konstruktoren + `OnEnterState()`
- **WormsCore/Movement**: `AWormCharacter` (Health, `PeakFallSpeed`, Knockback, Status, `IWormSimulationBlocker`, **P5.5**: `MaxWalkSpeed>=400`, `JumpZVelocity>=500`, `GravityScale=1.0`, `DefaultLandMovementMode=MOVE_Walking`, **Neu 2026-12-13**: `EnsureRuntimeMoveIMC()` + `IsMoveIMCSanitized()` + `SanitizeMoveIMC()` für WASD-Root-Cause-Fix), `UWormMovementComponent` (`CMOVE_NinjaRope`, `CMOVE_Jetpack`, `CMOVE_Parachute`), `UWormRopeComponent` (`WrapPoints`, `bAllowRopeAttach`), `UWormInputConfig` (C++-Klasse)
- **WormsCore/Weapons**: `UWormBallisticsComponent` (`1/120s` Substeps, `PredictTrajectory`, **Neu**: `SetShooterPawn` für Collision-Ignore), `AWormProjectileBase` (**Neu**: `SetRootComponent(GreyboxMesh)`, `SetShooterForTrajectory`), `UWormPayloadRegistry` (Crater/Knockback/Cluster/Status), `UWormWeaponDefinition` (`DefaultPayloadName` + `EnsureDefaultPayload()`, `AWormGameMode::PopulateWeaponPayloads()` in `InitGame`)
- **WormsCore/GameMode**: `AWormGameMode` (Team-Queues, Wind, `ActiveScheme`, `TurnStates`, `SetViewTargetWithBlend`, Projektil-Kamera, `DefaultHUDWidgetClass`, `SpawnLightingFallback` für DirectionalLight + SkyLight + SkyAtmosphere-Component bei fehlendem Lighting im Map, `RestartPlayer`-Override gegen Duplicate-Pawn, **Neu**: `FSlateApplication::Get().SetAllUserFocusToGameViewport()` in StartPlay + PossessNextWorm)
- **WormsCore/UI**: `UWormHUDWidget` (Delegate-basiert, null Tick-Polling, **P5.6**: C++-UMG-Layout via `NativeOnInitialized`, Live-Countdown via `NativeTick`, Wind-Indikator), `UWormMainMenuWidget` (**P1.2**: **Sub-Panel-System** via `UWidgetSwitcher` (7 Panels: Main, Skirmish, OpenWorld, Armory, MapCreator, ModManager, Settings), **Skirmish-Parameter** (TeamCount, WormsPerTeam, RealtimeMode, 2DMode, LevelMap, Scheme), **Echtzeit-Modus** fixiert WormsPerTeam auf 1, **Match starten**-Button mit `FInputModeGameOnly` + `bShowMouseCursor=false`, `RemoveFromParent()` vor `OpenLevel` für Slate-Fokus-Release)
- **WormsModSDK**: `UWormModManagerSubsystem` (`Mods/*/mod.json`, Payload-Overrides, `schemes[]` mit Safe-Clamping, Runtime-WAV-Voicebank-Loader, `.pak`-Mount + Clean-Unmount via `RemovePlatformFile` in `Deinitialize()`; Mount läuft vor `LoadMods()` + erzwungenem AssetRegistry-Scan; **P1.2**: `GetAllManifests()`, `GetManifest()`, `SetModEnabled()`, `IsModEnabled()` für Mod-Manager-Panel)
- **Content & Plugins**: `Content/Maps/TestIsland.umap`, `Content/Weapons/` (8 Waffen-DAs mit `DefaultPayloadName`), `Plugins/WormsBaseGame/Content/` (`VoxelMaterials/DA_Mat_*`, `UI/WBP_WormHUD`), `Mods/ExampleCommunityMod/` (`mod.json`, `ExampleMod.pak`)
- **Tools/**: `CodeGraphMCP/worms_graph_mcp.py`, `Scripts/` (`create_test_map.py`, `create_voxel_materials.py`, `create_hud_widget.py`, `set_weapon_default_payloads.py`, `create_input_assets.py`)

### Greybox-Visuals (P5.1, 2026-12-09)
- **Character**: `GreyboxMesh` (Cube-Scale 0.6/0.6/1.6, Kapsel-Proxy) + `GreyboxNose` (Zylinder-Richtung) in `AWormCharacter`-Konstruktor; Input-Fallback `/Game/Input/DA_WormInputConfig` via `StaticLoadObject` in `PostInitializeComponents`
- **Projektil**: `GreyboxMesh` (Sphere-Scale 0.25) in `AWormProjectileBase` (**Neu**: RootComponent)
- **Ninja-Seil**: `RopeSegmentInstances` (ISM Cylinder) in `UWormRopeComponent`, live via `UpdateRopeVisuals()` bei `FireRope`/`DetachRope`/`AdjustLength`
- **Ballistik**: Trajectory-Preview-Dots (ISM Sphere 0.3) bereits via `ShowTrajectory()`/`HideTrajectory()` in `UWormBallisticsComponent`
- **Voxel**: `/Game/Materials/M_VoxelTerrain` (VertexColor) lazy-load in `InitializeFromDensityFunction`; `Content/Materials/M_VoxelTerrain.uasset` vorhanden
- **BasicShapes-Hinweis**: UE 5.8 hat KEINE `/Engine/BasicShapes/Capsule` → Cube-Proxy statt Kapsel

## Abgeschlossene Meilensteine (Vergröbert)
- [x] **P0–P4 – Core Architecture:** Build-Pipeline, Voxel-SDF-Mesher, Turn-State-Machine, Ninja-Seil, Ballistik, Runtime-Payloads, ModSDK & HUD (26/26 Tests)
- [x] **P1.1–P1.5 – Pre-Alpha UX & Tools:** EnhancedInput-Assets, Greybox-Meshes, VertexColor-Terrain, 7-Panel-Hauptmenü, Settings/VRAM-Presets, `F12`-Bug-Reporter & Stream-Modus
- [x] **P2.1–P2.4 – Taktik, KI, Levels & Spielmodi:** Ammo/Crates/SuddenDeath, `AWormAIController`, 3 Themen-Levels (*Sunbleached Atoll*, *Ironclad Foundry*, *Obsidian Caldera*), Klassik-2D-Modus & Echtzeit-Modus (*Liero*-Style)
- [x] **P3.1–P3.2 – Alpha Meta-Progression & Cosmetics:** XP/Rang/Scrap-System, Waffen-Unlocks, 5 Squad-Perks (+ Turnier-Deaktivierung), 6 Cosmetic-Typen (*Hats, Gravestones, Voicebanks, Skins, Banner, VictoryAnims*)
- [x] **P4.1–P4.2 – Map-Creator & OpenWorld:** Voxel-Sculpting-Brushes + Symmetrie, Objekt-Marker, `.wmap`/Mod-Export, Random-Map-Generator mit Live-Vorschau, OpenWorld-Archipel mit 3 Fraktions-Forts, Trigger-Zonen, Schnellreise & SaveGame-Persistenz
- [x] **P5.1–P5.2 – Online-Multiplayer & Beta-Vorbereitung:** Server-authoritative Replikation (Turn, Voxel-Krater-Log, Movement, Ballistik), Lobby-Browser, Pre-Match-Lobby, Mod-Checksums, Multi-Team/Hybrid, Chat/Pings/Taunts, Spectator, Killcam, AI-Disconnect-Recovery, Anti-Cheat-Validierung, Stats-Balancing & SaveGame-Migration v2 (103/103 Tests)
- [x] **P1.1–P1.6 – Beta-UI: Hauptmenü-Funktionalität:** Skirmish-Panel (EditableTextBox TeamCount/WormsPerTeam, 2D-Checkbox, Echtzeit-Checkbox), Settings-Panel (GraphicsPreset-ComboBox, 4 Audio-Slider, Sensitivity-Slider, InvertY-Checkbox), Level/Scheme-Dropdown via AssetRegistry, `UWormGameInstance` Parameter-Uebergabe MainMenu→GameMode, Integration-Test (105/105 Tests)
- [x] **Bugfix-Sprints (2026-12-10 bis 2026-12-13):** Slate-Fokus-Release, Projectile-RootComponent + Muzzle-Offset, Voxel-Collision-Reassert, Worker-Thread-Data-Race-Fix, `MOVE_FALLING`-Recovery & Runtime-WASD-IMC-Fix (PIE verifiziert)

## Offene Restpunkte (Pre-Visual-Pass)
- [ ] **Manueller PIE-Smoke-Check:** Projektil-Kollision, Voxel-Krater, `PostActionResolve` ohne Timeout & `MOVE_FALLING`-Landung visuell gegenprüfen
- [ ] **P5.1D – Voice-Chat (Optional):** Push-to-Talk über Online Subsystem + Stream-Mode-Mute-Toggle
- [ ] **P5.2 – Performance & VRAM-Hardening:** Cluster-Explosions-Stresstest auf OpenWorld & Levels (`>= 40 FPS` auf 4-GB-VRAM-Target | `>= 60 FPS` auf 8-GB-VRAM-Target)
- [ ] **WASD-Manualtest PIE**: Noch nicht bestätigt von User.
- [ ] Manueller Test: Projektil-Kollision
- [ ] Manueller Test: Voxel-Krater
- [ ] Manueller Test: Hovering-Worms
- [ ] Manueller Test: PostActionResolve ohne 10s-Timeout
- [ ] Manueller Test: MOVE_FALLING recovery (Wurm landet nicht mehr stuck)

---

## P6.1 – Visuelles Verschönern & Art-Pass (Feinjustierte Arbeitspakete)

### P6.1a – Menü-Redesign & Hintergrundszene (`UWormMainMenuWidget` & `MainMenu.umap`)
- [ ] **UI-Styling-System:** C++-Styling-Helper (`UWormMenuStyleDataAsset` oder Style-Structs) für einheitliche Buttons (Normal/Hovered/Pressed/Disabled), Rahmen, Akzentfarben, Schatten und Typografie in `UWormMainMenuWidget`
- [ ] **Panel- & Übergangs-Polish:** Alle 7 Sub-Panels (Main, Skirmish, OpenWorld, Armory, MapCreator, ModManager, Settings) mit sauberem Padding, Icons, Hover-Feedback und sanften Einblend-Animationen ausstatten
- [ ] **Hintergrundszene (`MainMenu.umap`):** Tropische Hero-Insel mit animiertem Wasser-Shader, Post-Process-Volume (Bloom, Tone-Mapping, sanftes Depth-of-Field), SkyAtmosphere-Beleuchtung und platzierten Props/Würmern
- [ ] **Verification:** `Worms.UI.MainMenuNavigationComplete` + visuelle Prüfung im `-game`-Start

### P6.1b – Level 1 (*Sunbleached Atoll*) Visual-Overhaul
- [ ] **Atmosphäre & Beleuchtung:** Tropisches Licht-Setup (warme tiefstehende Sonne, türkises SkyLight, ExponentialHeightFog) für `Sunbleached Atoll` in `AWormGameMode` / Level-Preset hinterlegen
- [ ] **Wasser- & Strand-Visuals:** Animiertes Ozean-Material (`M_TropicalWater` mit Wellen-Normals, Tiefenfarbe und Küstenschaum) auf `SpawnWaterPlane()` zuweisen; Sand-Schicht (Material-ID für Beach/Sand) am Übergang zum Wasser im Insel-Generator ergänzen
- [ ] **Vegetation & Holzbrücken-Assets:** Detaillierte Palmen-Meshes (Stamm + Wedel-Krone) und Planken-Holzbrücken-Meshes inkl. PBR-Texturen unter `Plugins/WormsBaseGame/Content/Environment/` anlegen und in `SpawnLevelProps()` verdrahten
- [ ] **Verification:** `Worms.Levels.SunbleachedAtoll` Test + `-game` Screenshot-Check

### P6.1c – Globales Textur- & Voxel-PBR-Upgrade (`M_VoxelTerrain`)
- [ ] **PBR-Textur-Sets erstellen/importieren:** Kachelbare Albedo-, Normal- und ORM-Texturen (`Roughness/AO`) für `Grass`, `Dirt`, `Rock`, `Sand`, `PalmWood`, `Steel` und `Obsidian` unter `Content/Textures/Terrain/` anlegen
- [ ] **Triplanar-Voxel-Shader (`M_VoxelTerrain`):** `M_VoxelTerrain` von flacher VertexColor auf Triplanar-Mapping umbauen, das anhand der encoded VertexColor / Material-ID nahtlos zwischen Gras-Top, Erde, Fels und Thema-Materialien überblendet
- [ ] **Prop- & Terrain-Material-Sync:** `FWormChunkMesherTask` Vertex-Attribute (Material-ID + Slope/Normal-Maske) für saubere Kantenübergänge ohne Stretching anpassen
- [ ] **Verification:** Headless Material-Compile + `Worms.Voxel.*` Tests + 8-GB-VRAM-Budget-Check

### P6.1d – Wurm-Aussehen: Schnecken-Redesign (`AWormCharacter`)
- [ ] **Schnecken-Mesh & Komponenten-Hierarchie:** Greybox-Cube-Proxy in `AWormCharacter` durch mehrteilige Schnecken-Silhouette ersetzen:
  - `SnailBodyMesh` (länglicher, geschwungener Schneckenkörper + Kopf mit Augenstielen)
  - `SnailShellMesh` auf eigenem `ShellSocket` am Rücken (markantes spiralförmiges Schneckenhaus, ausblendbar/kombinierbar mit `HatSocket` auf dem Kopf)
- [ ] **Schnecken-Materialien & Team-Tinting:** Dynamische Material-Instanzen (`UMaterialInstanceDynamic`) für Haut (leicht glänzender Subsurface-Look) und Schneckenhaus (Spiraltexur mit automatischer Team-Farbgebung + Cosmetic-Shell-Skins)
- [ ] **Schnecken-Bewegungs- & Zustands-Feedback:** Prozedurale Animations-Offsets in `AWormCharacter::Tick()` (Kriech-Squash-&-Stretch beim Laufen, Schneckenhaus-Neigung bei Sprung/Seil, kurzes Einziehen in das Haus bei Schaden/Explosion)
- [ ] **Verification:** `Worms.Visuals.SnailCharacterSetup` Test (prüft Meshes, Sockets, Team-Material-Parameter & Cosmetic-Kompatibilität)

### P6.1e – Waffen-Textur-Assets & Verlinkung (`UWormWeaponDefinition`)
- [ ] **Waffen-Mesh- & Textur-Assets anlegen:** Für alle 8 Basis-/Spezialwaffen (`Bazooka`, `Grenade`, `ClusterBomb`, `Shotgun`, `FirePunch`, `Dynamite`, `HomingPigeon`, `BananaBomb`) eigene 3D-Meshes + PBR-Texturen (`Albedo`, `Normal`, `ORM`) unter `Plugins/WormsBaseGame/Content/Weapons/` erstellen
- [ ] **Datenmodell & Verlinkung (`UWormWeaponDefinition`):** Properties `WeaponMesh` (`TSoftObjectPtr<UStaticMesh>`), `WeaponMaterial` (`TSoftObjectPtr<UMaterialInterface>`) und `MuzzleSocketOffset` in `UWormWeaponDefinition` ergänzen und in allen `DA_Weapon_*.uasset` sowie `UWormModManagerSubsystem` (JSON-Override) verlinken
- [ ] **In-Hand-Rendering (`AWormWeaponToolBase`):** Ausgerüstete Waffe sichtbar am `WeaponSocket` von `AWormCharacter` spawnen, im Aim-Modus entlang `AimPitch` ausrichten und beim Holstern/Retreat ausblenden
- [ ] **Verification:** Automation-Test `Worms.Visuals.WeaponAssetLinks` (iteriert alle `UWormWeaponDefinition`-Assets und prüft gültige Mesh-/Material-Referenzen + Socket-Attachment)

### P6.1f – Explosions-Animationen & Kampf-VFX (`AWormProjectileBase` & Niagara)
- [ ] **Niagara-Explosions-Systeme (`Content/VFX/`):** Mehrstufige Niagara-Emitter-Assets erstellen:
  - `NS_Explosion_Standard` (Kern-Feuerball, expandierender Druckwellen-Ring, Funken-Burst, Voxel-Trümmerstücke, aufsteigende Rauchwolke)
  - `NS_Explosion_Cluster` & `NS_Explosion_Fire` (angepasste Farben/Sub-Emitter für Splitter- und Brandwaffen)
- [ ] **Mündungsfeuer & Projektil-Trails:** `NS_MuzzleFlash` beim Abfeuern an `MuzzleSocketOffset` sowie `NS_ProjectileTrail` (Rauch-/Glühspur) an `AWormProjectileBase` anbinden
- [ ] **Dynamische Radius-Skalierung & Camera-Shake:** `AWormProjectileBase::Detonate()` skaliert Explosions-VFX, Decal-Krater-Brandspur und `UCameraShakeBase` proportional zu `FWormCraterPayload::Radius`
- [ ] **Verification:** `Worms.Visuals.ExplosionVFXTrigger` Test + `-game` Detonations-Test