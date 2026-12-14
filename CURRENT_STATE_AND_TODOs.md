# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-14 · **P5.2 SaveGame-Versionierung & Packaging** · Build Exit 0 · 103/103 Tests (inkl. `Worms.Settings.SaveGameMigration`) · Branch `main`

## Current State

### UE-5.9-Projektkonfiguration (NEU)
- `.uproject`: EngineAssociation `5.9`. Plugins: GeometryScripting, GeometryProcessing, WormsBaseGame, WormsModSDK
- `Source/*.Target.cs`: `BuildSettingsVersion.V8`, `EngineIncludeOrderVersion.Unreal5_9`
- Build-Scripts: `build_ue5.ps1` → `EngineDir = "D:\Epic Games\UE_5.9"`
- `build_ue5.ps1`: Default-EngineDir `D:\Epic Games\UE_5.8\UE_5.8`
- `Binaries/Win64`: Editor-DLLs + `WormsMayhem.exe` (Game-Target Win64 Development)
- `Config/DefaultEngine.ini`: GlobalDefaultGameMode `/Script/WormsCore.WormGameMode`, Startup/DefaultMap `/Game/Maps/MainMenu.MainMenu`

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

## Abgeschlossene Meilensteine
- [x] **P0 – Build-Setup**: UE 5.8 Headless-Build (`build_ue5.ps1`) + Game-Target (`WormsMayhem.exe`)
- [x] **P1 – Core Prototype**: `TestIsland.umap`, prozedurale Voxel-Insel, `AWormCharacter`-Spawn/Possess, 3rd-Person ↔ Aim Kamera, Bazooka-Krater
- [x] **P2 / P2.2 – Vertical Slice**: Ninja-Seil-Wrapping, Turn-State-Machine, 8 Waffen-DAs + Runtime-Payload-Hydration (`UWormPayloadRegistry`), `ExampleCommunityMod`-Loading, `QWEN.md` Sync
- [x] **P3 – Gameplay-Loop (Pakete B, C, E)**: `EnhancedInput`-Bindings, Jetpack/Parachute/Rope, 3D-Ballistik-Vorhersage, Fallschaden, Knockback/Status-DoT, OOB-Kill-Z, Delegate-HUD (`UWormHUDWidget` + `WBP_WormHUD`)
- [x] **P4 – Modding & Polish (Pakete A, D, E)**: JSON-Payload-Overrides, `schemes[]`-Loader, Voxel-Material-Schichtung (`Grass`/`Dirt`/`Rock`/`Bedrock`), WAV-Voicebanks, Kamera-Blends & Audio-Hooks (26/26 Automation-Tests grün)
- [x] **P5.1 – In-Game-Verdrahtung**: EnhancedInput-Assets, Greybox-Meshes, Runtime-Spawning, GameMode-Fallback, Lighting-Fallback
- [x] **P5.2 – Klassische Taktik**: Ammo-Limit, Sudden-Death-Wasseranstieg, Airdrop-Crates (29/29 Tests grün)
- [x] **P5.2 – Waffen-/Perk-/AI-Balancing**: Balancing-Test-Suite `Worms.Balancing.WeaponStats` + `Worms.Balancing.PerkStats` validiert Payload-Grenzen (KnockbackForce≤2000, Damage≤100, CraterRadius≤1000, Duration≤30, TickDamage≤50) und Perk-Effekt-Clamps (0.0–1.0, MaxHPBonus≤500) · Build Exit 0, **102/102 Tests grün**
- [x] **P5.2 – SaveGame-Versionierung & Packaging**: `WORMSAVEGAME_CURRENT_VERSION 2`, `SaveGameVersion`-Property, `MigrateSaveGame()` Downgrade-Load, `package_release.cmd` UE 5.9 + Shipping · Build Exit 0, **103/103 Tests grün**
- [x] **P5.4 – Packaging**: Headless Cook & Package via `BuildCookRun` (IO Store, Oodle, 31/31 Tests)
- [x] **P1.1 – Roadmap Greybox/EnhancedInput**: 15 Input-Assets, Greybox-Meshes, VertexColor-Material + **BUGFIX** `SpawnWaterPlane()` crash-fix (`StaticLoadObject`)
- [x] **P1.2 – Hauptmenü-Navigation vervollständigen**: `UWormMainMenuWidget` (7 `BlueprintNativeEvent`-Nav-Stubs + **C++-Fallback via `NativeOnInitialized()`**: 7 Buttons: Skirmish, OpenWorld, Armory, Map-Creator, Mod-Manager, Settings, Quit), **Sub-Panel-System** (`UWidgetSwitcher`-basiert, 7 Panels: Main, Skirmish, OpenWorld, Armory, MapCreator, ModManager, Settings), **Skirmish-Parameter** (TeamCount, WormsPerTeam, RealtimeMode, 2DMode, LevelMap, Scheme), **Echtzeit-Modus** fixiert WormsPerTeam auf 1, **Match starten**-Button mit `FInputModeGameOnly` + `bShowMouseCursor=false`, **Mod-Manager-Erweiterung** (`UWormModManagerSubsystem`: `GetAllManifests()`, `GetManifest()`, `SetModEnabled()`, `IsModEnabled()`), `WBP_WormMainMenu` (headless erzeugt), `Content/Maps/MainMenu.umap`, `AWormGameMode::SpawnMainMenuWidget()`-Wiring + **BUGFIX** `AWormCratePickup::HandleCollision` UFUNCTION (ensure-fix). **Automation-Test `Worms.UI.MainMenuNavigationComplete`** (prüft 7 Panels, Panel-Navigation, Skirmish-Parameter, Echtzeit-1-Wurm-Sperre, Match starten-Button). Build & Tests (63/63) grün.
- [x] **P1.5 – Stream-Modus**: `UWormSaveGame` Stream-Flags, `UWormSettingsSubsystem` Sanitize/ViewerNames, `UWormHUDWidget` KillFeed · Tests `Worms.StreamMode.Toggle` (36/36 gruen)\n- [x] **P1.4 – Bug-Report-Funktion**: `UWormSettingsSubsystem` Stream-Modus (Privatsphaere-Masking, DMCA-safe Audio-Flag, Viewer-Namen via `Mods/StreamNames.json`, Clean-HUD, Kill-Feed) + 1 Test (`Worms.StreamMode.Toggle`) · **36/36 Tests grün** (F12-Trigger, Diagnose-Paket mit Context-JSON + Log + Screenshot, HTTP-POST + Offline-Fallback), `AWormCharacter` F12-Bind · Tests `Worms.BugReport.Package` + `Worms.BugReport.Submit` (35/35 gruen)\n- [x] **P1.3 – Settings & SaveGame**: `UWormSaveGame` (Presets/Audio/Gameplay), `UWormSettingsSubsystem` (Load/Save-Slot, `ApplyGraphicsPreset`, Clamping, Character-Propagation), `AWormCharacter` Sensitivitaets-Wiring, GameMode-Init-Hook · Tests `Worms.Settings.SaveGame` + `Worms.Settings.Subsystem` (33/33 gruen)\n- [x] **P2.3 Level 1 – Sunbleached Atoll**: Inselkette (`IslandCount`, `IslandSpacing`, `HeightVariance`), Palm-Props (Material-ID 5), Wind aus Scheme (`WindStrength`, `WindDirectionDegrees`), `SpawnLevelProps()` (Palm/Barrel-Scan + Brücken), `Worms.Levels.SunbleachedAtoll` Test · Build grün, 46/46 Tests\n- [x] **P2.3 Level 2 – Ironclad Foundry**: Industrie-Festung (`IslandType=1`, `FortressFloors`, `SteelBeamDensity`, `ShaftWidth`, `ExplosiveBarrelsPerFloor`), Material-ID 6 (Steel, `bAllowRopeAttach=false`), Material-ID 7 (Barrel), Schacht-Generierung, Etagen-Struktur, `Worms.Levels.IroncladFoundry` Test · Build grün, 46/46 Tests\n- [x] **P2.3 Level 3 – Obsidian Caldera**: Vulkan-Krater (`IslandType=2`, `LavaHeight`, `ObsidianArchDensity`, `WindGustStrength`, `LavaRisePerTurn`), Material-ID 9 (Obsidian, zerbrechlich), Krater-Struktur (tiefes Zentrum, hoher Rand), `RaiseLavaLevel()` Sudden Death, Windböen-Tick, `Worms.Levels.ObsidianCaldera` Test · Build grün, 46/46 Tests\n- [x] **P3.1 – Meta-Progression**: `UWormProgressionSubsystem` (XP, Rang, Währung), `UWormPerkAsset` (Featherweight, Pyromaniac, Rope Virtuoso, Heavyweight, Wind Whisperer), `UWormCosmeticAsset` (Hat, Gravestone, Voicebank, Weapon Skin, Team Banner, Victory Animation), Freischalt-Logik + Ausrüstung, Tests (3/3) · Build grün
- [x] **P3.2 – Cosmetics Foundation**: `UWormCosmeticAsset` (6 Typen: Hat, Gravestone, Voicebank, WeaponSkin, TeamBanner, VictoryAnimation), `UnlockCost`/`RequiredRank`/`CosmeticMesh`/`VoicebankPath`, `UWormProgressionSubsystem::UnlockCosmetic()`/`EquipCosmetic()`/`GetEquippedCosmetic()`, Tests (1/1) · Build grün
- [x] **No-Bedrock Terrain**: Bedrock (`MaterialId == 4`) aus `WormsVoxel`, `UWormVoxelChunkComponent`, `AWormVoxelWorld`, `WormIslandGenerator` & `Tools/Scripts/` entfernt; 100% zerstörbar bis `KillZ` (`Worms.Voxel.FullDestructibilityNoBedrock`)
- [x] **P4.1 – Map-Creator Random Map Preview & Bake**: `AWormMapEditorMode` + `UWormMapEditorWidget` (Seed/Randomize, Live-Preview-Kamera, Biome/Scale/Cavern/Bridge/Mirror, Spawn/Barrel-Marker, Bake -> Editable Chunks, Sculpting, `.wmap` & Mod-Export, `Worms.MapEditor.RandomMapPreviewAndBake`) · 45/45 Tests grün
- [x] **P4.1 – Sculpting Brushes & Object Placement**: `EWormSculptBrushShape` (Sphere/Box/Cylinder), `EWormSculptMode` (Add/Subtract/Smooth), `SculptWithBrush()` mit Mirror-Symmetrie (X-Achse), `PlaceObjectMarker()`/`RemoveObjectMarker()`, `.wmap`-Persistenz `placedObjects`, Tests `Worms.MapEditor.SculptingBrushes` + `Worms.MapEditor.ObjectPlacement` · 55/55 Tests grün
- [x] **P4.2a – OpenWorld GameMode + Overworld Voxel-Streaming**: `AWormOpenWorldGameMode` (Squad-Verwaltung `CycleToNextWorm()`/`PossessActiveWorm()`, prozedurale Archipel-Generierung via `FWormIslandParams`, Lighting-Fallback, deterministische Wind-Berechnung), 3 Tests `Worms.OpenWorld.GameModeInitialization` + `Worms.OpenWorld.VoxelGeneration` + `Worms.OpenWorld.SquadManagement` · 58/58 Tests grün
- [x] **P4.2b – Gegnerische Forts & Fraktionen**: `AWormFort` (3 Fraktionen: RostBrigade, TiefseeKorsaren, ObsidianGarde), Boss-Wurm-Spawn (200 HP, 1.5x Scale), Verteidigungs-Lights (PointLight 5000 intensity), XP/Währungs-Belohnung bei Eroberung (`UWormProgressionSubsystem`), `CaptureFort()` + `IsCaptured()`, 2 Tests `Worms.OpenWorld.FortSpawning` + `Worms.OpenWorld.FortCapture` · 61/61 Tests grün
- [x] **P4.2c – Proximity-Triggered Battle-Missions**: `AWormFortTriggerZone` (AVolume + UBoxComponent 500x500x200, Overlap-Event, Missions-Overlay-Stub, Belagerungs-Start-Stub), 1 Test `Worms.OpenWorld.FortTriggerZone` · 61/61 Tests grün
- [x] **P4.2d – Overworld-Progression & Weltzustand**: `MarkFortCaptured()`/`IsFortCaptured()`/`AreAllFortsCaptured()` + Boss-Blueprint-Unlock, `FastTravelToFort()`, `CheckWorldState()`, `SpawnUnlockableBridges()`, `UpdateFlagVisual()`, 2 Tests · 9/9 OpenWorld-Tests grün
- [x] **P4.2e – SaveGame-Integration für Overworld-Progression**: `UWormSaveGame` Progressions-Felder (XP, Currency, Perks, Cosmetics, Weapons, Forts, BossBlueprints), `UWormProgressionSubsystem` Save/Load via `UGameplayStatics`, `SaveProgressionWithWorld()`/`LoadProgressionWithWorld()` für Headless-Tests, 1 Test `Worms.OpenWorld.SaveGamePersistence` · 10/10 OpenWorld-Tests grün
- [x] **P5.1A – Server-Authoritative Turn- & Match-Logik**: `AWormGameState` (12+ replicated UPROPERTY fields: ActiveTeamIndex, ActiveWormIndex, TurnTimeRemaining, CurrentPhaseTag, CompletedTurnCount, ServerWindVelocity, bMatchOver, WinningTeamIndex, ServerWaterZ, Team0WormCount, Team1WormCount + 3 Multicast RPCs: SyncCraterHistory, UpdateTurnState, MatchOver), `AWormPlayerState` (TeamIndex, PossessedWorm, PlayerScore, TeamWormCount + SetPossessedWorm/AddScore), `AWormGameMode` wired to use GameState/PlayerState via `GameStateClass`/`PlayerStateClass` in constructor, `InitGame()` caches `WormGameState`, `StartTurnCycle()` calls `SyncGameStateTurnState()` + `SyncGameStateTeamCounts()`, 5 sync methods (`SyncGameStateTurnState`, `SyncGameStateWind`, `SyncGameStateTeamCounts`, `SyncGameStateMatchResult`, `GetWormPlayerState`), 5 Automation Tests `Worms.P5_1A.*` (GameStateCreation, PlayerStateCreation, WindReplication, TurnStateUpdate, MatchResult) · Build Exit 0, 75/75 Tests grün
- [x] **P5.1A – Deterministische Voxel-Synchronisation (inkl. Late-Join)**: `AWormVoxelWorld` IslandSeed + CraterCenters/CraterRadii/CraterFalloffSharpness Log, `RecordCrater()` (server: apply+log), `ApplyCraterFromSync()` (client), `AWormGameState::Multicast_SyncIslandSeed` (Reliable) + `Multicast_SyncCraterLog` (Unreliable) + Validate, `AWormGameMode::SyncVoxelWorldState()` wired in `SpawnVoxelIsland()`, `FWormCraterPayload::Execute()` HasAuthority server/client split, `UWormSchemeAsset::IslandSeed` property, `Worms.P5_1A.VoxelSyncSeed` test · Build Exit 0, 76/76 Tests grün
- [x] **P5.1A – Flüssige Movement-, Seil- & Ziel-Replikation**: 10 replicierte Properties in `AWormCharacter` (ReplicatedAimPitch, ReplicatedJetpackActive, ReplicatedParachuteActive, ReplicatedRopeAnchor, ReplicatedRopeLength, ReplicatedMoveInputX/Y, ReplicatedActorLocation/Yaw/Pitch), `SyncMovementStateToClients()` wired in `HandleMove`/`HandleLook`/`ToggleJetpack`/`ActivateParachute`/`FireRope`/`DetachRope`/`AdjustRopeLength`, alle 10 OnRep-Callbacks, `UWormRopeComponent` public accessors (`SetAnchorPoint`, `SetCurrentRopeLength`, `UpdateRopeVisuals`), `Worms.P5_1A.MovementReplication` test · Build Exit 0, 77/77 Tests grün
- [x] **P5.1A – Deterministische Ballistik- & Payload-Replikation**: 4 replicierte Properties in `AWormProjectileBase` (`ReplicatedLaunchVelocity`, `ReplicatedLaunchPosition`, `ReplicatedWindVelocity`, `ReplicatedPayloadCount`), `SyncLaunchStateToClients()` wired in `BeginPlay()`/`LaunchProjectile()`, `GetWindVelocity()` accessor in `UWormBallisticsComponent`, alle 4 OnRep-Callbacks, `Worms.P5_1A.BallisticsReplication` test · Build Exit 0, 79/79 Tests grün
- [x] **P5.1B – Lobby-Browser & Verbindungsarten**: `AWormLobbySubsystem` (`IOnlineSession`, `FOnlineSessionSettings`, `FOnlineSessionSearch`, `FOnlineSessionSearchResult`), Session-Erstellung (public/privat + Passwort + Invite-Code via `FOnlineSessionSetting`), Session-Suche, Session-Beitritt, 4 Delegates (`OnLobbyCreated`, `OnSessionSearchComplete`, `OnPlayerJoined`, `OnPlayerLeft`), OnlineSubsystem+OnlineSubsystemUtils Plugins, `Worms.P5.1B.LobbySubsystem` test · Build Exit 0, 80/80 Tests grün
- [x] **P5.1B – Pre-Match-Lobby-Screen**: `UWormPreMatchLobby` (Team-Konfiguration: Namen, Farben, Wurm-Namen, Cosmetics, KI-Bots; Level/Scheme/Custom-Map-Auswahl; Ready-Check mit `OnAllPlayersReady`-Delegate, `TryStartMatch()`), 3 Delegates (`OnLobbyReady`, `OnPlayerReadyChanged`, `OnAllPlayersReady`), `Worms.P5.1B.PreMatchLobby` test · Build Exit 0, 81/81 Tests grün
- [x] **P5.1B – Mod-Checksum-Abgleich & Auto-Sync**: `UWormModManagerSubsystem::ComputeModContentHash()` (FSHA1 ueber alle Mod-Dateien), `CheckModChecksums()`, `LocalModChecksums` Map; `AWormLobbySubsystem::ValidateModChecksums()` + `OnModChecksumMismatch`-Delegate; `FWormModManifest::ContentHash`/`NetworkVersion` Felder; `Worms.P5.1B.ModChecksum` test · Build Exit 0, **82/82 Tests grün**
- [x] **P5.1C – Multi-Team, Echtzeit & Allianzen**: `UWormSchemeAsset` MaxTeamCount (2-6) + WormsPerTeam, `AWormGameMode` Team0Queue..Team5Queue als separate UPROPERTY + `GetTeamQueueByIndex()` switch-accessor, `AWormGameState::TeamWormCounts` (TArray<int32>) + `UpdateTeamCounts()`, InitGame clamped MaxTeamCount + Echtzeit erzwingt WormsPerTeam=1, `Worms.P5_1C.MultiTeamScheme` + `Worms.P5_1C.TeamQueueAccess` + `Worms.P5_1C.GameStateTeamCounts` Tests · Build Exit 0, **85/85 Tests grün**
- [x] **P5.1E – Turnier- & Fairness-Optionen**: `UWormSchemeAsset` bRandomizeSpawnDistribution + SuddenDeathGraceTurns + MaxTurnLimit, `AWormGameMode` Tournament-Flags (bTournamentMetaPerksDisabled, bTournamentRandomSpawn, bTournamentSuddenDeathGrace, TournamentMaxTurnLimit, bTournamentTurnLimitReached) + ShouldApplyMetaPerks/ShouldEliminateForWater/IsTurnLimitReached, SpawnWormsAtPlayerStarts randomisierte Positionen, StartTurnCycle Turn-Limit + Grace-aware SuddenDeath, IsSuddenDeathActive grace-aware, 3 Tests `Worms.P5_1E.*` (TournamentScheme, GameModeTournament, TournamentSuddenDeathGrace) · Build Exit 0, **90/90 Tests grün**
- [x] **P5.1F – In-Game Chat & Taunt-/Voicebank-Rad**: `FWormChatMessage` (Team/All/System-Kanal), `FWormTacticalPing` (Attack/Defend/Move/Danger/Coordinate), `FWormTauntEvent` (8 Taunt-Typen + VoicebankId), `UWormChatSubsystem` (GameInstanceSubsystem) mit ChatHistory (max 100), ActivePings (TickPings), EventTag-Mapping, `AWormGameState` Multicast-RPCs (ChatMessage/TacticalPing/TauntEvent) + Validate-Helper, `AWormCharacter::PlayTauntSound()` + `EquippedVoicebankId` Property, 3 Tests `Worms.P5_1F.*` (ChatTypes, GameStateChatRPCs, ChatSubsystem) · Build Exit 0, **93/93 Tests grün**
- [x] **P5.1G – Spectator-Modus & Join-in-Progress**: `EWormSpectatorMode` (FreeFly/FollowWorm/FollowProjectile), `AWormSpectatorPlayerState` mit SpectatorMode + ObservedWorm/Projectile + bSpectatorActive + CanRejoin(), `AWormPlayerState` bWormSpectatorMode + SetIsSpectator/GetIsSpectator/GetTeamIndex, `AWormGameState` SpectatorCount + Multicast_SpectatorModeUpdate, `AWormGameMode` MarkPlayerAsSpectator/AllowSpectatorRejoin/ChangeSpectatorMode, 2 Tests `Worms.P5_1G.*` (SpectatorState, GameStateSpectator) · Build Exit 0, **95/95 Tests grün**
- [x] **P5.1H – Action-Replay / Killcam**: `EWormKillcamTriggerType` (MultiKill/Environmental/FinalBlow), `FWormKillcamTriggerEvent` mit IsValid()-Validierung, `AWormCharacter::LastDamager` für Kill-Attribution, `AWormGameMode` RecordKill/CheckKillcamTrigger/GetRecentKillCount + MultiKill-Window (3s, Threshold 2), `AWormGameState::Multicast_KillcamTrigger` + TriggerKillcam, 2 Tests `Worms.P5_1H.*` (KillcamTypes, GameStateKillcam) · Build Exit 0, **97/97 Tests grün**
- [x] **P5.1I – Disconnect- & Crash-Recovery**: `AWormGameMode::Logout()` Override + `HandlePlayerDisconnect`, `AssignAIControllerToWorm` (SpawnActor `AWormAIController` + Possess), `bAIOntakeOnDisconnect` (default true), Fallback `RemoveWormFromQueue` + `AbortActiveTurn`, 1 Test `Worms.P5_1I.DisconnectRecovery` · Build Exit 0, **98/98 Tests grün**
- [x] **P5.1I – Server-seitige Validierung (Anti-Cheat)**: `AWormGameMode::CanFireWeapon()` (turn owner + retreat phase + ammo check), `ValidateAndFire()` (HasAuthority + CanFireWeapon + cooldown check + ChargePower clamp [0.1,1.0] + ConsumeAmmo + Weapon->Fire()), `IsWormTurnOwner()`, `IsRetreatPhase()`, 1 Test `Worms.P5_1I.AntiCheatValidation` · Build Exit 0, **99/99 Tests grün**

## Bugfix-Sprint 2026-12-10 (RootComponent, Slate-Fokus, Voxel-Kollision, Data-Race)

### Fix 1: Slate-Widget-Fokus & WASD+Mouse-Input
- [x] `WormMainMenuWidget.cpp`: `RemoveFromParent()` vor `OpenLevel` → Slate-Fokus wird freigegeben
- [x] `WormGameMode.cpp` StartPlay: `FSlateApplication::Get().SetAllUserFocusToGameViewport()`
- [x] `WormGameMode.cpp` PossessNextWorm: `FSlateApplication::Get().SetAllUserFocusToGameViewport()`
- [x] `WormCharacter`: Settings bereits korrekt (bUseControllerRotationYaw=true, CameraBoom->bUsePawnControlRotation=true, TargetArmLength=500)

### Fix 2: ProjectileRootComponent, Muzzle-Offset & Voxel-Krater
- [x] `WormProjectileBase.cpp` Konstruktor: `SetRootComponent(GreyboxMesh)` statt `SetupAttachment(RootComponent)`
- [x] `WormWeaponToolBase.cpp` Konstruktor: `SetRootComponent(BallisticsComponent)` (Base-Klasse geändert zu `USceneComponent`)
- [x] `WormWeaponToolBase.cpp` Fire: Muzzle-Offset `StartLocation + SafeDirection * 50.0f`
- [x] `WormBallisticsComponent`: `SetShooterPawn(APawn*)` → ignoriert Schützen in Collision-Traces
- [x] `WormProjectileBase.h`: `SetShooterForTrajectory(APawn*)` public Interface
- [x] Detonate findet VoxelWorld via `TActorIterator` und ruft `ApplySphericalCrater` auf (bereits korrekt)

### Fix 3: Hovering Worms & PostActionResolve 10s-Timeout
- [x] `WormVoxelWorld.cpp` InitializeWorld: `SetCollisionEnabled(QueryAndPhysics)` + `ECC_Pawn` Block nach `SetComplexAsSimpleCollisionEnabled`
- [x] `WormVoxelChunkComponent.cpp` RebuildMeshSync/FinishAsyncRebuild: Collision nach Mesh-Rebuild re-asserten
- [x] `AWormCharacter::IsSimulationSettled`: bereits korrekt (bIsKnockedBack, bIsFalling, MOVE_Falling Check)

### Fix 4: MTAccessDetector Data-Race
- [x] `WormChunkMesherTask.h`: `ChunkWorldOrigin` (FVector) statt UObject-Zugriff auf Worker-Thread
- [x] `WormChunkMesherTask.cpp`: Inline `WorldToLocalVoxel` Logik (kein UObject-Call auf Worker-Thread)
- [x] `WormVoxelChunkComponent.cpp` TriggerAsyncRebuild: `CachedChunkOrigin` auf GameThread cachen, by-value in Task übergeben

## Bugfix 2026-12-10 (MOVE_FALLING stuck + IMC_WormAim WASD)

### Fix 5: MOVE_FALLING stuck recovery
- [x] `WormCharacter.cpp` Konstruktor: `WalkableFloorAngle` 50→60, `AirControl=0.65f`
- [x] `WormCharacter.cpp` Tick(): MOVE_Falling stuck-recovery — velocity near-zero → LineTrace + OverlapBlockingTestByChannel unter Kapsel → force MOVE_Walking

### Fix 6: IMC_WormAim fehlte WASD
- [x] `create_input_assets.py` IMC_WormAim-Sektion: WASD→IA_Move Mappings (W/Swizzle, S/Swizzle+Negate, D, A/Negate)
- [x] Assets regeneriert via RPC (15+8 mappings bestätigt)

### Fix 7: InputConfig ConstructorHelpers::FObjectFinder
- [x] `WormCharacter.cpp` Konstruktor: `FObjectFinder<UWormInputConfig>` als primärer Load, `StaticLoadObject` als Fallback
- [x] `SetupPlayerInputComponent` Legacy-Fallback: UE_LOG Guard

## WASD-Physics-Blocker Fix 2026-12-11

### Blocker 1: Collision auf Kind-Meshes deaktiviert
- [x] `WormCharacter.cpp` Konstruktor: `GreyboxMesh` → `SetCollisionEnabled(NoCollision)`, `SetCollisionResponseToAllChannels(ECR_Ignore)`, `SetGenerateOverlapEvents(false)`
- [x] `WormCharacter.cpp` Konstruktor: `GreyboxNose` → identische Collision-Disable-Calls
- [x] `WormWeaponToolBase.cpp` BeginPlay: iteriert alle `UPrimitiveComponent`-Kinder via `GetComponents()` und deaktiviert Collision auf jedem
- [x] `WormWeaponToolBase.cpp` BeginPlay: `#include "Components/PrimitiveComponent.h"` hinzugefügt
- [x] `UWormBallisticsComponent` erbt von `USceneComponent` (nicht `UPrimitiveComponent`) — keine Collision-Calls im Konstruktor möglich

### Blocker 2: Movement-Settings + FindFloor-Diagnostik
- [x] `WormCharacter.cpp` Konstruktor: `MaxAcceleration=2048`, `WalkableFloorAngle=65`, `AirControl=0.85`, `bUseFlatBaseForFloorChecks=true` (direkte Bitfeld-Zuweisung, kein Setter in UE 5.8)
- [x] `WormCharacter.cpp` BeginPlay: `FFindFloorResult` + `FindFloor(GetActorLocation(), FloorInfo, true)` nach Unstuck-Logik — wenn `!bBlockingHit || !bWalkableFloor` → force `MOVE_Walking` + `Velocity=Zero`
- [x] `WormCharacter.cpp` Tick: 0.5s-throttled Diagnostic-Log (`Loc`, `Vel`, `MoveMode`, `MaxWalk`, `Grounded`, `CurrentFloor.FloorDist`)
- [x] `WormCharacter.h`: `float DiagTickTimer = 0.0f` privater Member hinzugefügt

### Blocker 3: Build & Verify
- [x] Build: `build_ue5.cmd` Exit 0 (Editor + Game-Target)
- [x] Tests: `Automation RunTests Worms` → 61/61 Success, 0 Failures
- [x] `CURRENT_STATE_AND_TODOs.md` aktualisiert

## MOVE_DIAG Diagnostics + Spawn-Offset Fix 2026-12-11

### Diagnose-Logging (Goal 6d7862d3)
- [x] `WormCharacter.cpp` HandleMove: `[MOVE_DIAG]` Logging — Raw Input, Controller-State, TurnState, MoveMode, MoveDir (bereits vorhanden)
- [x] `WormCharacter.cpp` Tick: `[MOVE_DIAG] Fall START` bei `bFalling` false→true Transition
- [x] `WormCharacter.cpp` Tick: `[MOVE_DIAG] Fall ENDE -> MOVE_Walking` bei `bFalling` true→false mit PeakFallSpeed
- [x] `worms-graph query_impact` für `AWormCharacter`, `AWormGameMode`, `UWormTurnStateMachine` — 2-Hop Abhängigkeiten verifiziert

### Verifikation
- [x] MainMenuWidget: `RemoveFromParent()` vor `OpenLevel()` ✅
- [x] GameMode: `SetInputMode(FInputModeGameOnly)`, `SetShowMouseCursor(false)`, `SetAllUserFocusToGameViewport()` ✅
- [x] VoxelChunk: Collision re-assert in `RebuildMeshSync()`/`FinishAsyncRebuild()` ✅
- [x] PawnClientRestart: IMC-WormDefault registriert via `ApplyInputMappingContexts(true)` ✅

### Spawn-Offset Fix
- [x] `WormGameMode.cpp` SpawnWormsAtPlayerStarts: Offset von `CapsuleHalfHeight + 50.0f` → `CapsuleHalfHeight + 15.0f` (zwei Stellen: SafeSpawnZ + FMath::Max-Fallback)

### Build & Tests
- [x] `build_ue5.cmd` Exit 0
- [x] `Automation RunTests Worms` → 62/62 Success, 0 Failures (inkl. `Worms.Input.RuntimeMoveIMC`)
- [x] `CURRENT_STATE_AND_TODOs.md` aktualisiert

## Offene Tasks
- [x] Git commit + push (MOVE_DIAG + Roadmap) — erledigt: `575bd98` auf `origin/main` (HEAD == origin/main)
- [x] **WASD-Root-Cause-Fix (2026-12-12/13)**: Asset-IMCs verloren Swizzle/Negate-Modifier (Python `map_key()`-Kopie-Referenz) → alle WASD-Keys füllten nur X-Achse (`RawAxis=(1,0)`). **Fix**: C++-Runtime-IMC (`EnsureRuntimeMoveIMC()`) als autoritative WASD-Quelle + Runtime-Sanitize (`SanitizeMoveIMC()`) der Asset-IMCs. **NEU**: `IsMoveIMCSanitized()` strikt (W=Swizzle, S=Swizzle+Negate, A=Negate, D=plain). Runtime-IMC attach nur als Fallback wenn Default-Kontext nicht sanitär. Build Exit 0, **62/62 Tests** (inkl. `Worms.Input.RuntimeMoveIMC`).
- [x] **Asset-Cleanup (2026-12-13)**: `IMC_WormAim_FIXED` gelöscht, `DA_WormInputConfig` neu erzeugt (referenziert jetzt `IMC_WormDefault` + `IMC_WormAim`), `.gitignore`-Ausnahme für `!Content/Input/*.uasset`, Git-Index bereinigt.
- [x] **WASD-Manualtest PIE**: Bestätigt von User ("WASD WORKING NOW!!!").
- [ ] Manueller Test: Projektil-Kollision, Voxel-Krater, Hovering-Worms
- [ ] Manueller Test: PostActionResolve ohne 10s-Timeout
- [ ] Manueller Test: MOVE_FALLING recovery (Wurm landet nicht mehr stuck)

## P2.4 – Echtzeit-Modus (Liero-Style, 2026-12-10)

### Implementierung
- [x] **Scheme-Properties (`UWormSchemeAsset`)**: `bIsRealTimeMode`, `WeaponCooldownMultiplier`, `RealTimeMatchDurationSeconds`, `RealTimeRespawnLives`, `SuddenDeathTimeSeconds`
- [x] **ModSDK-JSON-Support**: Alle 5 neuen Felder mit Safe-Clamping in `WormModManagerSubsystem.cpp`
- [x] **Native Gameplay Tag**: `Worms_Turn_RealTimeBattle` (`UE_DECLARE_GAMEPLAY_TAG_EXTERN` / `UE_DEFINE_GAMEPLAY_TAG`)
- [x] **Neuer State `UWormTurnStateRealTimeBattle`**: Keine Input-Blocker, kontinuierliche Simulation (kein Turn-Ende durch Timer)
- [x] **GameMode-Realtime-Logik**: `InitGame` registriert 6. State, `StartPlay` verzweigt auf RealTimeBattle, `Tick` dekrementiert Match-/SuddenDeath-Timer + zeitbasierter Wasseranstieg (100cm/2s)
- [x] **Waffen-Cooldowns**: `CooldownSeconds` in `UWormWeaponDefinition`, `WeaponCooldownByWorm`-Map in GameMode, `IsWormOnCooldown()`-Helper, Fire()-Integration in `WormWeaponToolBase`
- [x] **Automation-Tests**: `Worms.RealTime.SingleWormPerTeamAndCooldowns` (Cooldown-Tracking + 1-Wurm-Regel), `Worms.RealTime.SuddenDeathTimer` (Timer-Decrement + SuddenDeath-Trigger + Wasseranstieg)

### Technical Notes
- `BlueprintReadOnly` kann nicht auf private Members → public/protected Sektion für P2.4-Members
- `TObjectPtr<AWormCharacter>`-Map-Keys: `Cast<AWormCharacter>(GetInstigator())` statt `APawn*`
- Test-FullCycle erwartet jetzt 6 States (statt 5) nach RealTimeBattle-Registrierung

## P3.1 – Meta-Progression: Unlocks & Perks (2026-12-10)

### Implementierung (bereits vorhanden aus P3.1-Commit)
- [x] **Freischaltbare Waffen:** `UWormWeaponDefinition::UnlockCost` (int32, default 0 = sofort verfügbar), `UWormProgressionSubsystem::UnlockWeapon()`, `IsWeaponUnlocked()`, `GetUnlockedWeapons()`
- [x] **Waffen-Perks:** `UWormWeaponDefinition`-Perk-Effekte: `ClusterSplitterBonus`, `CraterRadiusBonus`, `RopeWinchSpeedBonus` (float-Multiplikatoren)
- [x] **Squad-Perks:** `UWormPerkAsset` mit `FallDamageReduction`, `FireExplosionDamageBonus`, `RopeRangeBonus`, `MaxHPBonus`, `KnockbackReduction`, `TrajectoryPreviewExtension` (bereits in P3.1 implementiert)
- [x] **Fairness-Schalter:** `UWormSchemeAsset::bDisableMetaPerks` (bool, default false) → host-erzwungene Klassik-Turnier-Regeln

### Technical Notes
- `UWormProgressionSubsystem` nutzt `TMap<FString, int32>` für Weapon-Unlock-Tracking
- Weapon-Perk-Effekte werden in `AWormCharacter::ApplyPerkEffects()` auf `MaxHealth`, `FallDamageMultiplier` etc. angewendet

## P5 – Playable Standalone, Taktik-Tiefe, 2D-Modus & Packaging (Next Actionable Steps)

### P5.1 – In-Game-Verdrahtung & Standalone-Spielbarkeit
- [x] **EnhancedInput-Assets & Default-Zuweisung**: Headless UE-Python-Skript (`Tools/Scripts/create_input_assets.py`) erstellen, das `UInputAction`s (`IA_Move`, `IA_Jump`, `IA_Look`, `IA_ToggleAim`, `IA_FireRope`, `IA_RopeLength`, `IA_Jetpack`, `IA_Parachute`, `IA_CycleWeapon`, `IA_ChargeFire`), `IMC_WormDefault` (WASD, Space, Maus, RMB, E, Mausrad, Q, F, Tab, LMB) und `DA_WormInputConfig` unter `Content/Input/` erzeugt und als Default in `AWormCharacter` / `AWormGameMode` hinterlegt
- [x] **Sichtbare 3D-Zielparabel & VertexColor-Material**: Im Aim-Modus `PredictTrajectory()`-Punkte über instanziierte Meshes/Spline-Dots (statt reiner Editor-`DrawDebugLine`) rendern und sicherstellen, dass `UWormVoxelChunkComponent` ein Default-Material mit `VertexColor`-Node nutzt (damit `Grass`/`Dirt`/`Rock`/`Bedrock` in `WormsMayhem.exe` farbig erscheinen)
- [x] **Standalone-Smoke-Test (`WormsMayhem.exe`)**: `WormsMayhem.exe` starten (0 extra VRAM-Last) und Bewegung, Ninja-Seil, Waffenwechsel, Schusskraft, Explosion, HUD-Updates und Hot-Seat-Turn-Wechsel visuell prüfen
- [x] **Runtime-Spawning & Kamera-Fixes**: `DefaultPawnClass = AWormCharacter::StaticClass()` (TNotNull-Crash-Fix), `SpawnVoxelIsland()` mit `TActorIterator`-Guard, `SpawnLightingFallback()` (DirectionalLight + SkyLight + SkyAtmosphere-Component), `TestIsland.umap` via `Tools/Scripts/create_test_map.py` regeneriert (load-or-create + SkyAtmosphere-Actor)
- [x] **GameMode-Fallback im `-game`-Editor-Build**: `GlobalDefaultGameMode` in `Config/DefaultEngine.ini` auf `/Script/WormsCore.WormGameMode` (ohne `A`-Präfix) korrigiert + `WormsCore` `LoadingPhase` in `WormsMayhem.uproject` auf `PreDefault` gesetzt. Smoke-Test (`-game -windowed`) läuft stabil, 26/26 Automation-Tests grün.

### P5.5 – Movement-Fix & Duplicate-Pawn-Prävention
- [x] **Input-Gating-Freeze & Terrain-Seam**: `PossessedBy()` sofort `RefreshTurnInputGating()` (WASD nicht mehr blockiert), Terrain-Sweep aus `PossessedBy()` entfernt (Z=304.35 Hover-Fix), Spawn-Z auf `SurfaceZ+111` korrigiert (CapsuleHalfHeight 96+15)
- [x] **Movement-Properties**: `MaxWalkSpeed>=400`, `JumpZVelocity>=500`, `GravityScale=1.0`, `DefaultLandMovementMode=MOVE_Walking` in `AWormCharacter`-Konstruktor
- [x] **Duplicate-Pawn-Fix**: `RestartPlayer(AController*)`-Override in `AWormGameMode` possess direkt `ActiveWorm` statt UE-Auto-Spawn bei PlayerStart
- [x] **HandleMove Warning-Log**: Einmalige Warnung bei blockiertem Input (`IsActionAllowed(false)`) für Debugging

### P5.6 – C++-UMG-HUD & Live-Countdown
- [x] **Programmatisches UMG-Layout**: `NativeOnInitialized()` in `UWormHUDWidget` baut 6 Widgets (TopLeft: Worm/Team/HP, TopCenter: Phase/Countdown, TopRight: Wind, BottomLeft: Weapon/Ammo, BottomCenter: Charge-Bar, Center: Winner-Banner) ohne Blueprint-Abhängigkeit
- [x] **HUD-Fallback**: `SpawnHUDForLocalPlayer()` nutzt `UWormHUDWidget::StaticClass()` wenn `DefaultHUDWidgetClass` null, `AddToViewport(10)` für Z-Order
- [x] **HUD-Binding-Order**: `SpawnHUDForLocalPlayer()` NACH `StartNextTurn()` in `StartPlay()` (initiale Werte gefüllt)
- [x] **Live-Countdown**: `NativeTick()` aktualisiert TopCenterText mit Phase + `GetTurnTimeRemaining()` pro Frame
- [x] **Wind-Indikator**: `HandleWormPossessed()` aktualisiert TopRightText mit normalisiertem Windvektor (Pfeile + Prozent)
- [x] **Widget-Updates**: `RefreshActiveWormState()`/`RefreshMatchState()` pushen Werte an C++-Widgets (HP, Waffe, Ammo, Charge, Winner)

### P5.2 – Klassische Worms-Taktik-Mechaniken
- [x] **Munitions-Limit & Turn-Skip**: `AmmoCount` (`-1` = unendlich) und `RetreatTimeOverride` pro `UWormWeaponDefinition` ergänzt + `ConsumeAmmo`/`ResetWeaponAmmo`/`GetAmmoCount` in `AWormGameMode` + `SkipActiveTurn()` + `IA_SkipTurn`-Input + Test `Worms.Weapons.AmmoAndSkipTurn`
- [x] **Sudden Death & Wasseranstieg**: `SuddenDeathTurnThreshold` und `WaterRisePerTurn` in `UWormSchemeAsset` + `CurrentWaterZ`-Init in `InitGame()` + `RaiseWaterLevel()` + `SpawnWaterPlane()` + Test `Worms.Turn.SuddenDeathWaterRise`
- [x] **Airdrop-Crates (`AWormCratePickup`)**: Fallschirm-Kisten (HP-Reward) mit `IWormSimulationBlocker`, Spawn bei `TurnStart` via `SpawnCrateForCurrentTurn()` + `Collect()` mit `Heal()` + Test `Worms.World.CrateDropPickup`

### P5.3 – Klassischer 2D-Modus („mit allem drum und dran")
- [x] **Scheme- & Mod-Flag (`UWormSchemeAsset` & `WormsModSDK`)**: `bIs2DMode`, `PlaneY` (`0.0f`) und `CameraDistance2D` (`1800.0f`) ergänzt + JSON-Support (`"is2DMode"`, `"planeY"`, `"cameraDistance2D"`) in `UWormModManagerSubsystem` + Default-Scheme `DA_Scheme_Classic2D` & `Set2DModeEnabled(bool)`
- [x] **2D-Physik-, Ballistik- & Bewegungs-Lock (`Y = PlaneY`)**: Links/Rechts-Bewegung entlang X (`Yaw = 0°`/`180°`), stufenloses Pitch-Zielen (`-85°` bis `+85°`), Vorwärtssprung + klassischer **Backflip** (`IA_Backflip`), strikter Y-Plane-Lock (`WindVelocity.Y = 0`, `Velocity.Y = 0`, `Y = PlaneY`) für Würmer, Projektile, Cluster-Splitter, Ninja-Seil und Crates
- [x] **2D-Kamera & 2D-Fadenkreuz**: Seitliche 2D-Kamera entlang der Y-Achse (Zoom per Mausrad, sanftes Tracking auf aktiven Wurm & Projektile) + sichtbares 2D-Ziel-Fadenkreuz vor dem Wurm in der X-Z-Ebene
- [x] **2D-Voxel-Querschnittsinsel (`AWormVoxelWorld`)**: Im 2D-Modus schmale Querschnittsinsel (begrenzte Y-Tiefe mit `Grass`/`Dirt`/`Rock`/`Bedrock`-Schichtung + Bögen/Höhlen) erzeugen und Krater über die gesamte Y-Tiefe ausstanzen
- [x] **2D-HUD & Automation-Tests**: Links/Rechts-Windbalken + `bIs2DMode`-Status im `UWormHUDWidget` + Tests `Worms.Mode2D.PlaneLockAndBackflip` und `Worms.Mode2D.VoxelSliceAndCrater`

### P5.4 – Packaging & Mod-Distribution
- [x] **Headless Cook & Package (`Win64`)**: `RunUAT.bat BuildCookRun` für `WormsMayhem` (`Win64 Development`) getestet und verifiziert. `package_release.cmd` staged Mods, baut mit IO Store + Oodle (27.79%), archive nach `Build/Win64Release/`. 494 Pakete cooked (117.78 MiB). 31/31 Automation-Tests grün.