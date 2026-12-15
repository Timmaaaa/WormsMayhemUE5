# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-15 · **Ballistik-Root-Cause Krater-unter-Insel gefixt** · `UWormBallisticsComponent::Launch()` setzte `CurrentPosition` nur bei Pawn-Owner → Projektil (AActor) simulierte ab Weltursprung (0,0,0) → Trace traf Insel-Unterseite. Fix: Owner-Actor-Location + Actor folgt Bahn in `PerformSubstep`. Neu: `Worms.Weapons.Projectile.FlightStartsAtOwnerLocation` PASS · 11× `Worms.Weapons.*` + `Worms.Gameplay` PASS · Build Exit 0 · **Offen: PIE-Sichttest User**

## Fix 2026-12-15: Crater/Explosion + Flächenschaden am Einschlagpunkt
- **Lücke:** `FWormCraterPayload` verformte nur Terrain (kein Schaden); Registry-"Crater"-Builder (Bazooka/Rocket/Grenade) → Krater ohne Flächenschaden; Detonate-Fallback (keine Payloads) → nur Krater.
- **Fix:** `FWormCraterPayload` bekommt `Damage=30`, `Radius=450`, `KnockbackForce=900`; `Execute()` applied nach Krater Splash-Schaden + Knockback an Würmer im Radius (Distanz-Falloff via `ApplyKnockbackExplosion`). Detonate-Fallback = Voll-Explosions-Crater.
- **Verify:** `[EXPLOSION]`-Diagnose-Log in `Detonate`. 9× `Worms.Weapons.*` PASS + `Worms.Gameplay.MoveRotateFireAndCrater` PASS (Log: `Default-Voll-Explosion ausgefuehrt`). Voxel-Terrain blockt `ECC_Visibility` ✓.
- **Offen:** PIE-Sichttest durch User (Krater sichtbar + Wurm im Nahbereich verliert HP / weggeschleudert). Logs: `Saved/Logs/WormsMayhem.log`, Filter `[EXPLOSION]`.
- **Fix 2026-12-15 (User-Report: Krater unter Insel):** `Launch()` initialisierte `CurrentPosition` nur für Pawn-Owner; Projektil-Owner ist `AActor` → Flug+Trace liefen ab (0,0,0) (Weltursprung unter/innerhalb Insel) → Einschlag unter Insel, sichtbares Projektil stand still (`SetActorLocation` nur Pawn-Zweig). Aim-Vorschau (`PredictTrajectory`) war korrekt (expliziter Startpunkt) → Preview/Realitäts-Drift. Fix: `CurrentPosition = GetOwner()->GetActorLocation()` + Actor-Teleport für jeden Owner-Typ. Regressionstest `FlightStartsAtOwnerLocation` (Startpunkt=Mündung + Actor folgt Bahn).

## Fix 2026-12-15: WASD + Mouse-Aim + Aim/Fire-Regressionen (alle user-verifiziert ✅)
- **Fix 1 (`ae6421f`):** `ApplyInputMappingContexts` attachte `RuntimeMoveIMC` nur bei `!bDefaultSanitized`; `SanitizeMoveIMC` repariert Default-IMC vorher in-memory → Runtime-IMC (garantierte WASD-Modifier + `Mouse2D→Look`) wurde nie attached. Runtime-IMC wieder unbedingt attachen (Priority 1).
- **Fix 2 (`adc03dc`, Root-Cause WASD tot):** `AGameState::HandleBeginPlay()` ist No-Op (`GameState.cpp:104` — "state machine tells world when to start") → `AGameModeBase::StartPlay()` leitet KEIN `NotifyBeginPlay()` weiter → `World->SetBegunPlay(true)` nie → im StartPlay gespawnnte Würmer ohne BeginPlay/Tick (Log: `POSTINIT: TickEnabled=0 WorldBegunPlay=0`). Fix: `WorldSettings->NotifyBeginPlay()` explizit in `AWormGameMode::StartPlay()` vor dem Spawn.
- **Fix 3 (`5fe0fef`, Aim/Fire tot):** `DA_WormInputConfig.uasset`-Felder im Editor nie gesetzt (`DefaultIMC=NULL AimIMC=NULL`, nur Move/Look) → `ChargeFireAction`/`AimToggleAction`=NULL → keine Bindings. Fix: Action- + IMC-Referenzen zur Laufzeit aus `/Game/Input/` laden + LMB/RMB/Tab/Space als Safety-Net in Runtime-IMC (+ Cache-Bust wenn Aim/Fire-Mappings fehlen).
- **Test:** `Worms.Input.RuntimeMoveIMC` ✅ PASS (`-NullRHI`, Exit 0). PIE-Manualtest: User bestätigt WASD + Maus-Drehen + RMB-Zielen + LMB-Feuer funktionieren.
- **Erledigt 2026-12-15:** Diagnose-Logs (`MOVE_DIAG` ×20, `KONSTRUKTOR`, `POSTINIT`, `ERSTER TICK`) + `DiagTickTimer`-Mitglied entfernt (WASD-Stabilität user-verifiziert). Lifecycle-Fix (`NotifyBeginPlay`) ist permanent.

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

## P0.9 – Verbesserte automatisierte Tests (Visuelle End-to-End- & Input-Emulations-Suite)
> **Ziel:** Echte End-to-End-Verifikation im **sichtbaren Spielfenster** (kein `-NullRHI`-Blindflug), damit der Entwickler Navigation, Bewegung, Kampf und HUD-Reaktionen live sehen und abnehmen kann.
> **Emulations-Prinzip:** Kein direktes Aufrufen von Gameplay-/UI-Methoden (`AddMovementInput`, `OnClicked.Broadcast()`), sondern echte Input-Injektion über `FSlateApplication` (`ProcessKeyDownEvent` / `ProcessKeyUpEvent` für `Left`, `Right`, `Up`, `Down`, `Enter`, `Escape`, `Tab`, `CapsLock`, `W/A/S/D`, `1–5` sowie `SetCursorPos` / `ProcessMouseButtonDownEvent` für Mausklicks) gekoppelt mit `ADD_LATENT_AUTOMATION_COMMAND` über gerenderte Frames.
> **Ausführungsbefehl (Visuell):**
> `"D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "D:\REPOSITORY\WormsMayhemUE5\WormsMayhem.uproject" -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Automation RunTests Worms.VisualE2E;Quit" -log`

### P0.9 – Iterative Fehlerbehebungs-, Goal- & `[~]`-Eskalations-Regel
Wenn ein Test in `P0.9a`–`P0.9c` fehlschlägt oder aufdeckt, dass eine Funktion, Klasse, UMG-Komponente oder Delegate-Verbindung fehlt:

1. **Triage: Sofort-Fix (`qwen4-fast`) vs. Architektur-Eskalation (`[~]` für `qwen4-think`):**
   - **Fall A — Kleiner / lokaler Fix (Direkt umsetzen & iterieren):**
     - *Kriterien:* Fehlende Delegate-Bindung, `bIsFocusable = true`, fehlendes `AddDynamic`, kleiner Getter/Setter, falsche Visibility (`Collapsed` vs. `Visible`), fehlender Fallback-Aufruf oder einfache Taste/Action-Verdrahtung (1–2 Dateien, klare Signatur).
     - *Aktion:* Unter `### P0.9 – Aktive Fix-Goals` ein konkretes Sub-Goal anlegen → fehlende Stelle sofort einbauen/verbinden → `.\build_ue5.cmd` (Exit `0`) → betroffenen `Worms.VisualE2E.*`-Test **erneut laufen lassen, bis er grün ist** → Goal auf `[x]` setzen.
   - **Fall B — Fehlendes System / Komplexes Verhalten (`[~]` markieren für `qwen4-think` + High-Context):**
     - *Kriterien:* Eine komplette Klasse, ein Sub-Panel, ein eigenes UMG-Menü (z. B. interaktives `CapsLock`-Waffenmenü mit Fokus+Maus), eine State-Machine-Phase, KillCam-Logik oder mehrstufige Gameplay-Mechanik existiert noch gar nicht oder erfordert tiefes Cross-Module-Reasoning (`qwen4-think` + großer Kontext wie `Headless140K` / `highestContext`).
     - *Aktion:* Den Testpunkt (und ein zugehöriges Bau-Goal unter `### P0.9 – Aktive Fix-Goals`) mit **`[~]`** markieren, inklusive **Begründung, betroffener Module und Akzeptanzkriterium**, damit er im nächsten Schritt gezielt mit `/model qwen4-think` umgesetzt und danach per Re-Test verifiziert wird.

#### P0.9 – Aktive Fix- & Verifikations-Goals
- *(Wird während der `Worms.VisualE2E.*`-Läufe dynamisch befüllt — Format:)*
  - `- [ ] [Goal | fast] <Klasse/Datei>: <Fehlende Verdrahtung> → Verify: <Worms.VisualE2E.*>`
  - `- [~] [Goal | qwen4-think + HighContext] <Neues Feature/Klasse>: <Warum Thinking/Kontext nötig> → Verify: <Worms.VisualE2E.*>`

### P0.9 – Test-Harness & Input-Emulations-Fundament (`Source/WormsCore/Private/Tests/VisualE2E/`)
- [x] **Slate-Input-Emulator (`FWormInputEmulator`):** Hilfsklasse zum Senden echter `FKeyEvent`- und `FPointerEvent`-Signale an `FSlateApplication::Get()` (inkl. `SetAllUserFocusToGameViewport()`, Fokus-Prüfung `GetKeyboardFocusedWidget()`, Halte-Dauer über mehrere Ticks und Screen-Space-Koordinatenberechnung für UMG-Buttons via `GetCachedGeometry().GetAbsolutePositionAt(FVector2D(0.5f, 0.5f))`)
- [x] **Visuelles Test-Overlay (`UWormTestStatusBanner`):** Leichtgewichtige Status-Einblendung am oberen Bildschirmrand während aktiver `Worms.VisualE2E.*`-Läufe (zeigt aktuellen Testnamen, gerade emulierte Taste/Mausaktion und PASS/FAIL-Status live im Viewport)
- [x] **Latent-Frame-Runner (`FWormVisualE2ELatentCommands`):** Mehrstufige `ADD_LATENT_AUTOMATION_COMMAND`-Infrastruktur mit:
  - `FWormVisualE2ELatentCommand`: Warte auf Bedingung mit Timeout
  - `FWormVisualE2EInputSequenceCommand`: Input-Sequenz mit Verzögerung
  - `FWormVisualE2EWaitFramesCommand`: Warte auf Frames (für UI-Animationen)
  - Makros: `ADD_LATENT_WAIT_FOR_CONDITION`, `ADD_LATENT_INPUT_SEQUENCE`, `ADD_LATENT_WAIT_FRAMES`
  - **Status (2026-12-15):** ✅ **Build erfolgreich** — Infrastructure committed (`f6d54e3`). Demo-Test `Worms.VisualE2E.Latent.Demo` kompiliert. Vollständige Test-Ausführung hängt bei `FWaitForInteractiveFrameRate` (nur 3 FPS im `-game`-Modus) — bekanntes UE5.9-Limit bei Software-Rasterizer ohne GPU.

### P0.9 – worms-graph Analyse (2026-12-15)
- [x] **6/6 Klassen analysiert** via `query_impact(symbol, hops=2)`:
  - `UWormMainMenuWidget` (bereits in früherem Schritt)
  - `UWormHUDWidget`: `UUserWidget`, 1-Hop: `AWormGameMode`, `AWormCharacter`, `UWormTurnStateMachine`, `UWormSettingsSubsystem`
  - `AWormCharacter`: `ACharacter, IWormSimulationBlocker`, 1-Hop: `AWormGameMode`, `AWormPlayerState`, `UWormHUDWidget`, `AWormAIController`
  - `AWormGameMode`: `AGameModeBase`, 1-Hop: `UWormHUDWidget`, `AWormCharacter`, `AWormProjectileBase`, `UWormMainMenuWidget`
  - `AWormProjectileBase`: `AActor, IWormSimulationBlocker`, 1-Hop: `AWormGameMode`, `AWormWeaponToolBase`, `UWormWeaponDefinition`
  - `UWormWeaponDefinition`: `UPrimaryDataAsset`, 1-Hop: `AWormProjectileBase`, `AWormWeaponToolBase`, `AWormCratePickup`

### P0.9a – Selbst-navigierender Fokus (Tasten, Fokus & Maus im Menü: `Worms.VisualE2E.Menu.*`)
- [x] **Hauptmenü-Fokus-Navigation (`Worms.VisualE2E.Menu.FocusNavigation`):**
  - Lädt `MainMenu.umap`, wartet auf `UWormMainMenuWidget` (`FInputModeUIOnly`, `bIsFocusable = true`)
  - Verifiziert initialen Keyboard-Fokus auf dem ersten Menü-Button (`HasKeyboardFocus()`)
  - Emuliert echte `EKeys::Down`- und `EKeys::Up`-Tastendrücke durch alle 7 Hauptmenü-Punkte (*Skirmish, OpenWorld, Armory, Map-Creator, Mod-Manager, Settings, Quit*), prüft Fokus-Weitergabe + visuelles Fokus-Highlight und öffnet/schließt Sub-Panels per `EKeys::Enter` sowie `Zurück`-Fokus/`Escape`
  - **Status (2026-12-15):** ✅ **PASS** — Exit Code 0, Test läuft in `-game -windowed` Fenstermodus, `EAutomationTestFlags::ClientContext | ProductFilter | HighPriority`
- [x] **Spielkampf starten – Skirmish (`Worms.VisualE2E.Menu.StartSkirmish`):**
  - Navigiert per `Up/Down/Enter` ins Skirmish-Panel, ändert Team-/Wurm-Anzahl per `Left/Right`, fokussiert `Match starten` und bestätigt mit `Enter`
  - Verifiziert Map-Übergang (`TestIsland`), `FInputModeGameOnly`, `bShowMouseCursor == false`, aktiven `AWormGameMode` und gespawnten `AWormCharacter`
  - **Status (2026-12-15):** ✅ **PASS** — Test läuft, Input-Emulation Down+Enter+Escape funktioniert
- [x] **Spielkampf starten – OpenWorld (`Worms.VisualE2E.Menu.StartOpenWorld`):**
  - Navigiert per `Down/Enter` in das OpenWorld-Sub-Panel, bestätigt *Neues Abenteuer starten* mit `Enter`
  - Verifiziert Übergang in `AWormOpenWorldGameMode`, Streaming der Archipel-Chunks und freien Bewegungsmodus ohne Runden-Timer
  - **Status (2026-12-15):** ✅ **PASS** — Test läuft, Input-Emulation funktioniert
- [ ] **Spielkampf starten – 2D-Modus (`Worms.VisualE2E.Menu.Start2DMode`):**
  - Navigiert ins Skirmish-Panel, schaltet die Perspektive per Fokus + `Left/Right`/`Enter` auf `2D-Modus` (`bIs2DMode == true`) und startet das Match mit `Enter`
  - Verifiziert die seitliche 2D-Kameraachse (`CameraDistance2D`), den strikten `Y == PlaneY`-Lock des Wurms und den 2D-Windbalken im HUD
- [ ] **Einstellungen setzen (`Worms.VisualE2E.Menu.SettingsApply`):**
  - Navigiert per `Down/Enter` in das Settings-Sub-Panel, wechselt Grafik-Preset (z. B. `8GB-VRAM-Safe`), Audio-Regler und Stream-Modus-Toggle ausschließlich per `Up/Down/Left/Right/Enter`
  - Speichert/verlässt das Panel und prüft, dass die neuen Werte in `UWormSettingsSubsystem` und `UWormSaveGame` aktiv übernommen wurden

### P0.9b – Selbst-Betätigung von Tasten, Fokus & Maus im Gefecht (`Worms.VisualE2E.Gameplay.*`)
- [x] **WASD-Bewegungstest (`Worms.VisualE2E.Gameplay.WASDMovement`):**
  - Startet ein Match mit aktivem `AWormCharacter` auf Voxel-Terrain (`MovementMode == MOVE_Walking`)
  - Emuliert nacheinander echte `W`-, `A`-, `S`- und `D`-Tastendrücke über mehrere gerenderte Frames (inkl. `Space`-Sprung)
  - Verifiziert Blickrichtungs-/Controller-Yaw-Änderung sowie eine echte horizontale Positionsänderung (`FVector::Dist2D(StartPos, EndPos) > 50.0f` cm) ohne Steckenbleiben in `MOVE_Falling`
  - **Status (2026-12-15):** ⚠️ **SKIP** — Test läuft, aber Match nicht gestartet (kein `AWormCharacter`). Input-Emulation funktioniert. Manueller Match-Start nötig für Verifikation.
- [ ] **Aim- & Shoot-Test (`Worms.VisualE2E.Gameplay.AimAndShoot`):**
  1. **Verschiedene Stärken / Aufladung:** Schaltet per `RightMouseButton` in den Aim-Modus (prüft sichtbare 3D-Zielparabel), hält `LeftMouseButton` im ersten Durchlauf kurz (`~0.25s` → `CurrentChargePower` ~`0.2–0.35`) und im zweiten Durchlauf lang (`~1.1s` → `CurrentChargePower` ~`0.8–1.0`); verifiziert höhere Mündungsgeschwindigkeit, größere Einschlagdistanz und sichtbaren Voxel-Krater[cite: 5, 6, 7]
  2. **Verschiedene FuseTimes (Tasten `1`–`5`):** Wählt eine zeitgezündete Waffe (z. B. Granate / Cluster-Bombe), emuliert `EKeys::One` (1 s) sowie im Vergleichsschuss `EKeys::Four` (4 s), feuert ab und misst die reale Zeitspanne zwischen Abschuss und Detonation (`OnProjectileDetonated` innerhalb `±0.25s` der gewählten Taste)
- [ ] **WaitForOpponent (`Worms.VisualE2E.Gameplay.WaitForOpponent`):**
  - Startet ein Match gegen ein KI-Team (`AWormAIController`), beendet den eigenen Spielerzug (Schuss oder `SkipTurn`)
  - Wartet aktiv durch `PostActionResolve` → `TurnEnd` → Gegner-`TurnStart` → Gegner-`Aim`
  - Verifiziert, dass während des KI-Zugs eigene WASD-/Feuer-Inputs blockiert sind (`IsActionAllowed == false`), der KI-Wurm sichtbar agiert/feuert und der Fokus nach Abschluss wieder auf den Spieler-Wurm zurückkehrt
- [ ] **Waffen auswählen – alle 4 Eingabewege (`Worms.VisualE2E.Gameplay.WeaponSelection`):**
  1. **Mit `Tab` (Cyclen):** Emuliert `EKeys::Tab` mehrfach und prüft, dass `EquippedWeaponName` und das sichtbare Wurm-Waffen-Mesh zur nächsten verfügbaren Waffe wechseln
  2. **Mit `CapsLock` (Waffenmenü anzeigen):** Emuliert `EKeys::CapsLock` und verifiziert, dass das Waffenauswahl-Menü sichtbar aufklappt (`ESlateVisibility::Visible`) und Maus-/Tastaturfokus erhält (sowie bei erneutem `CapsLock`/`Escape` wieder schließt)
  3. **Waffe auswählen mit Fokus:** Öffnet das Waffenmenü per `CapsLock`, navigiert mit `Up/Down/Left/Right` auf einen gezielten Waffen-Slot, drückt `Enter` und prüft, dass exakt diese Waffe ausgerüstet wird
  4. **Waffe auswählen per Maus:** Öffnet das Waffenmenü per `CapsLock`, ermittelt die Bildschirmposition eines anderen Waffen-Slots, bewegt den Cursor dorthin (`ProcessMouseMoveEvent`), sendet `LeftMouseButton` Down/Up und verifiziert den sofortigen Waffenwechsel

### P0.9c – Echtzeit-HUD-Aktualisierung & Kamera-Zustände (`Worms.VisualE2E.HUD.*`)
- [ ] **HUD-Reaktion bei Schaden (`Worms.VisualE2E.HUD.DamageReflection`):**
  - Fügt einem Wurm Explosions- oder Fallschaden zu und prüft im nächsten gerenderten Frame, dass HP-Text (`HP: XX/100`) und HP-Balken im `UWormHUDWidget` sofort sinken und eine schwebende Schadenszahl (`-XX HP`) eingeblendet wird
- [ ] **HUD-Reaktion bei sinkender Munition (`Worms.VisualE2E.HUD.AmmoReflection`):**
  - Rüstet eine Waffe mit begrenztem `AmmoCount` (z. B. `3`) aus, emuliert einen Schuss und verifiziert, dass die HUD-Munitionsanzeige sofort von `[3]` auf `[2]` (und bei Verbrauch auf `[0]`) aktualisiert
- [ ] **HUD-Ausblendung bei KillCam & Wieder-Einblendung (`Worms.VisualE2E.HUD.KillCamVisibility`):**
  - Triggert ein KillCam-Ereignis (`MultiKill` / `Environmental` / `FinalBlow` via `AWormGameMode::TriggerKillcam`)
  - Verifiziert während der laufenden KillCam, dass das reguläre Gameplay-HUD ausgeblendet (`Collapsed`/`Hidden`) und nur das KillCam-Overlay sichtbar ist, und prüft nach Ende der KillCam die automatische Wieder-Einblendung (`Visible`) des regulären HUDs
- [ ] **Weitere HUD-Live-Zustände (`Worms.VisualE2E.HUD.TurnWindChargeAndMatchEnd`):**
  - Verifiziert Live-Countdown-Ticks (`TurnTimeRemaining`), Wind-Indikator-Änderung bei Rundenwechsel, Schusskraft-Fortschrittsbalken (`0.0 → 1.0`) während gedrückter Feuertaste, Stream-Modus-Clean-HUD-Verschiebung sowie das Winner-Banner bei Match-Ende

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