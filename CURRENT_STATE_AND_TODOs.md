# CURRENT_STATE_AND_TODOs — WormsMayhemUE5

## Last Updated
2026-12-08 · Build grün · 26/26 Tests grün · Runtime-Waffen-Payloads via `UWormPayloadRegistry` (P2 + P2.2 complete) · Branch `main`

## Current State

### UE-5.8-Projektkonfiguration
- `.uproject`: EngineAssociation `5.8`. Plugins: GeometryScripting, GeometryProcessing, WormsBaseGame, WormsModSDK
- `Source/*.Target.cs`: `BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8`
- QWEN.md veraltet: nennt UE 5.5
- `build_ue5.ps1`: Default-EngineDir `D:\Epic Games\UE_5.8\UE_5.8`
- StructUtils: in CoreUObject, kein eigener Dependency-Eintrag
- `Binaries/Win64`: Editor-DLLs + `WormsMayhem.exe`
- `Config/DefaultEngine.ini`: GlobalDefaultGameMode + Default-Map

### Module
- **WormsCore/Voxel**: `AWormVoxelWorld` (Spatial-Hash, Material-Registry), `UWormVoxelChunkComponent` (16³ SDF, Material-IDs), `FWormChunkMesherTask` (async, Vertex-Colors), `WormsIsland::EvalIslandDensity` + `EvalIslandMaterialId`
- **WormsCore/Turn**: `UWormTurnStateMachine`, States: `TurnStart`, `Aim`, `PostActionResolve`, `Retreat`, `TurnEnd`
- **WormsCore/Movement**: `AWormCharacter` (Health, PeakFallSpeed, Knockback, Status), `UWormMovementComponent` (Jetpack, Parachute, NinjaRope), `UWormRopeComponent` (WrapPoints, bAllowRopeAttach-Check)
- **WormsCore/Weapons**: `UWormBallisticsComponent` (1/120s Substeps, PredictTrajectory), `AWormProjectileBase`, `UWormPayloadRegistry` (Crater/Knockback/Cluster/Status), `UWormWeaponDefinition.DefaultPayloadName` + `EnsureDefaultPayload()` (Runtime-Payloads; GameMode `PopulateWeaponPayloads()` fuellt alle `/Game/Weapons`-DAs in `InitGame`)
- **WormsCore/GameMode**: `AWormGameMode` (Team-Queues, Wind, ActiveScheme, TurnStates)
- **WormsModSDK**: `UWormModManagerSubsystem` (Mods/*/mod.json, Payload-Overrides, Schemes)
- **WormsBaseGame**: Content-only. `Content/VoxelMaterials` leer
- **Mods/ExampleCommunityMod**: `mod.json` valide, `ExampleMod.pak`
- **Tools/**: `CodeGraphMCP/`, `Scripts/create_test_map.py`, `Scripts/create_voxel_materials.py`

## P0 – Immediate Next Steps
- [x] Headless-Build verifiziert (Exit 0)
- [x] Game-Target gebaut

## P1 – Core Prototype
- [x] Test-Map + PlayerStart
- [x] Prozedurale Voxel-Testinsel
- [x] `AWormCharacter`-Spawn + Possess
- [x] Kamera-Wechsel 3rd-Person ↔ Aim
- [x] Bazooka-Krater-Test

## P2 – Vertical Slice
- [x] Ninja-Seil-Wrapping an Voxel-Kratern
- [x] Hot-Seat-Turn-Loop mit StateMachine
- [x] 7 Waffen-DAs headless erzeugt (Payloads via `UWormPayloadRegistry`)
- [x] Mod-Loading via ExampleCommunityMod
- [x] 12/12 Tests grün

## P2.2 – Vertical Slice (Abschluss)
- [x] Weapon-Payloads in DAs: Runtime via `UWormPayloadRegistry`, Editor-Nachtrag optional
- [x] Mod-SDK Payload-Overrides + Schemes mit Safe-Clamping
- [x] Doku-Sync: QWEN.md auf UE 5.8
- [x] Turn-States + GameMode-Verdrahtung

## P3 – Gameplay-Loop & Spielbarkeit
- [x] Input-Mapping & Waffen-Steuerung (Paket C)
- [x] Turn-Loop mit `AWormGameMode`
- [x] Fallschaden & Treffer-Feedback (Paket B)
- [x] Minimal-HUD (UMG)

## P4 – Modding-Pipeline & Polish
- [x] Scheme-Modding (Paket A)
- [x] Voxel-Materialien (Paket D)
- [x] Voicebank-Loader

---

# Comprehensive Goal: P3 (Gameplay-Loop & Spielbarkeit) & P4 (Modding-Pipeline & Polish)

## 1. Übergeordnete Vision & Zieldefinition
**WormsMayhemUE5** entwickelt sich vom kompilierbaren Vertical Slice (P2) zu einer **vollständig spielbaren, deterministischen 3D-Artillerie- und Taktik-Sandbox** mit geschlossener Hot-Seat-Rundenmechanik, vollständigem Ninja-Seil-/Jetpack-/Waffen-Input, physischem Schadens-/Knockback-Feedback, minimalem Taktik-HUD sowie einer 3-stufigen Community-Modding-Pipeline (JSON-Overrides, gekochte `.pak`/`.utoc`-Pakete und Custom-Blueprint-Hooks).

Alle Systeme müssen:
1. **Deterministisch & UI-entkoppelt** in C++ (`WormsCore` / `WormsModSDK`) verankert sein (Delegates statt harter UI-Kopplung).
2. **Modding-first** entworfen werden: Jede Waffe, jeder Spielmodus (`UWormSchemeAsset`), jedes Voxel-Material (`UWormVoxelMaterialAsset`) und jede Voicebank funktioniert identisch für `WormsBaseGame` und externe Community-Mods unter `Mods/*/`.
3. **Automatisiert testbar** sein (Headless UE-5.8-Automation-Tests unter `Worms.*`, verifizierbar über `.\build_ue5.ps1` ohne geöffneten Editor).

---

## 2. Teilziel P3: Geschlossener Gameplay-Loop & Spielbarkeit

### 2.1 Vollständiges Enhanced-Input- & Bewegungs-System (`WormsCore/Movement`)
* **Ziel:** Jeder Wurm (`AWormCharacter`) lässt sich flüssig in 3rd-Person und im Aim-Modus steuern, inkl. Spezial-Fortbewegung.
* **Technische Liefergegenstände:**
  * `UWormInputConfig` / `EnhancedInput`-Mappings (`IMC_WormDefault`, `IMC_WormAim`, `IMC_NinjaRope`) für Laufen, Springen/Backflip, Kamera-Wechsel (RMB), Waffen-Wechsel, Zielwinkel (Pitch/Yaw), Schusskraft-Aufladung (Hold/Release) und Feuern.
  * Anbindung der Custom Movement Modes (`CMOVE_NinjaRope`, `CMOVE_Jetpack`, `CMOVE_Parachute`) in `UWormMovementComponent::PhysCustom()` an den Input (Seil abfeuern, Seillänge anpassen `AdjustLength`, Seil lösen `DetachRope`, Jetpack-Schub mit Treibstoffverbrauch, Fallschirm-Automatik/-Toggle).
  * Live-3D-Zielparabel-Vorschau über `UWormBallisticsComponent` (identische `1/120s`-Substep-Simulation wie der echte Projektilflug inkl. `WindVelocity` und `WindInfluence`).
* **Akzeptanzkriterium:** Ein gespawnter Wurm kann auf `TestIsland` laufen, sich per Ninja-Seil über Krater schwingen, im Aim-Modus die exakte Flugbahn unter Windeinfluss sehen und ein Projektil mit variabler Schusskraft abfeuern.

### 2.2 Geschlossener Hot-Seat-Turn-Loop (`WormsCore/Turn` & `WormsCore/GameMode`)
* **Ziel:** Vollständige Rundensteuerung vom Rundenstart über Spielerzug, Rückzugsphase (Retreat) und Physik-Abwicklung bis zum nächsten Wurm.
* **Technische Liefergegenstände:**
  * Fehlende `UWormTurnStateBase`-States (`UWormTurnStateTurnStart`, `UWormTurnStateTurnEnd`) ergänzen und zusammen mit `Aim` (`PlayerControl`), `Retreat` und `PostActionResolve` in `UWormTurnStateMachine` instanziieren.
  * `UWormTurnStateMachine` direkt in `AWormGameMode` integrieren und an `UWormSchemeAsset` (`TurnTimeSeconds`, `RetreatTimeSeconds`, `GravityScale`, `FallDamageMultiplier`) koppeln.
  * Automatisierter Zustandsfluss:
    1. `TurnStart`: Windvektor neu würfeln/aktualisieren, Input sperren, Kamera auf aktiven Wurm fokussieren.
    2. `PlayerControl` (Aim): Countdown läuft; bei Schussabgabe Wechsel in `Retreat` (oder direkt `PostActionResolve`, falls Waffe keinen Retreat erlaubt); bei Zeitablauf direkt `PostActionResolve`.
    3. `Retreat`: Kurzer Flucht-Timer (`RetreatTimeSeconds`), Waffen gesperrt, Bewegung erlaubt.
    4. `PostActionResolve`: Blockiert solange mindestens ein `IWormSimulationBlocker::IsSimulationSettled() == false` meldet (fliegende Projektile, Cluster-Splitter, Voxel-Chunk-Rebuilds, fallende/rutschende Würmer).
    5. `TurnEnd`: Schaden auswerten, eliminierte Würmer aus der Team-Queue entfernen, Siegbedingung prüfen (`OnMatchEnded`), sonst `PossessNextWorm()`.
* **Akzeptanzkriterium:** Ein mehrstufiger Automation-Test (`Worms.Turn.GameMode.FullCycle`) durchläuft `TurnStart -> PlayerControl -> Retreat -> PostActionResolve -> TurnEnd -> PossessNextWorm` ohne manuelles Eingreifen.

### 2.3 Physisches Schadens-, Knockback-, Status- & Fallschaden-System (`WormsCore/Weapons` & `Movement`)
* **Ziel:** Explosionen, Stürze und Statuseffekte wirken spürbar und deterministisch auf Würmer und Terrain.
* **Technische Liefergegenstände:**
  * **Fallschaden:** In `AWormCharacter` die maximale Fallgeschwindigkeit (`PeakFallSpeed`) zwischen Absprung/Fallbeginn und Landung erfassen und bei Überschreiten einer Schwelle mit `ActiveScheme->FallDamageMultiplier` verrechnen; bei Schaden aktuellen Zug sofort beenden.
  * **Payload-Ausführung auf Würmer:** `FWormKnockbackPayload` (radialer Impuls + Übergang in ragdoll-/ballistischen Flugzustand, der als `IWormSimulationBlocker` gilt, bis der Wurm wieder ruht) und `FWormStatusPayload` (z. B. Gift-DoT pro `TurnEnd`, Feuer) vollständig implementieren.
  * **Out-of-Bounds / Wasser-Eliminierung:** Z-Kill-Plane unterhalb der Insel (`TestIsland`), die Würmer sofort eliminiert.
* **Akzeptanzkriterium:** Ein Explosionstest (`Worms.Weapons.Payloads.KnockbackAndDamage`) bestätigt HP-Abzug, Impulsvektor und korrekte `IsSimulationSettled()`-Blockierung während des Flugs.

### 2.4 Minimal-HUD & Taktik-Feedback (UMG / C++ `UserWidget`-Basis)
* **Ziel:** Alle spielrelevanten Informationen sind im Viewport sichtbar, ohne die C++-Kernlogik an Blueprints zu binden.
* **Technische Liefergegenstände:**
  * C++-Basisklasse `UWormHUDWidget` (in `WormsCore` oder `WormsMayhem`), die sich beim Initialisieren ausschließlich an die Delegates von `AWormGameMode`, `UWormTurnStateMachine` (`OnTurnPhaseChanged`) und dem aktuell possessierten `AWormCharacter` bindet.
  * Anzeige von: Team-HP-Balken, aktivem Wurm-Namen/HP, Runden-/Retreat-Countdown, Wind-Indikator (Richtung + Stärke), gewählter Waffe und Schusskraft-Balken.
  * Leichtgewichtiges UMG-Widget-Blueprint in `WormsBaseGame/Content/UI/WBP_WormHUD` als Standard-HUD.

---

## 3. Teilziel P4: Modding-Pipeline & Polish

### 3.1 Vollständige 3-Stufen-Community-Modding-Pipeline (`Plugins/WormsModSDK`)
* **Ziel:** Community-Ersteller können ohne Engine-Rebuild neue Waffen-Overrides, Spielmodi (`Schemes`), Audio-Voicebanks und gekochte `.pak`-Inhalte einbinden und sicher validieren.
* **Technische Liefergegenstände:**
  * **JSON-Payload-Overrides (`onDetonatePayloads`):** `UWormModManagerSubsystem` parst Payload-Arrays aus `Mods/*/mod.json` mithilfe von `UWormPayloadRegistry` und überschreibt oder erweitert `UWormWeaponDefinition::OnDetonatePayloads` deterministisch nach `LoadOrder`.
  * **Scheme-Loader (`schemes[]`):** Dynamische Instanziierung und Registrierung von `UWormSchemeAsset` aus `mod.json` (inkl. Validierung & Fallback-Clamping gegen ungültige Werte wie negative Timer oder `GravityScale <= 0`, damit fehlerhafte Mods das Spiel nie zum Absturz bringen).
  * **Voicebank-Loader:** Einlesen lokaler OGG/WAV-Dateien aus `Mods/<ModId>/Audio/` und Registrierung unter einer `VoicebankId` für Ereignisse (`TurnStart`, `Fire`, `Hurt`, `Victory`).
  * **Referenz-Mod `ExampleCommunityMod` vervollständigen:** `DA_Weapon_ClusterBomb` in `WormsBaseGame/Content/Weapons/` anlegen (dangling Reference auflösen) und sowohl `weapon.mega_cluster_bomb` als auch `scheme.hyper_cluster` per Automation-Test (`Worms.Mods.Manager.OverridesAndSchemes`) verifizieren.

### 3.2 Voxel-Material-System & Terrain-Optik (`WormsCore/Voxel` & `WormsBaseGame`)
* **Ziel:** Zerstörbares Terrain unterscheidet physisch und visuell zwischen Erdschichten, Fels und unzerstörbarem Kern.
* **Technische Liefergegenstände:**
  * `FWormChunkMesherTask` wertet `MaterialIds` pro Voxel aus, überträgt `SurfaceColor` / Material-Attribute in den `FDynamicMesh3` und berücksichtigt `BlastResistance` sowie `bAllowRopeAttach` in `ApplySphericalCrater` bzw. `UWormRopeComponent::FireRope`.
  * Erste `UWormVoxelMaterialAsset`-Instanzen (`DA_Mat_Grass`, `DA_Mat_Dirt`, `DA_Mat_Rock`, `DA_Mat_Bedrock`) in `WormsBaseGame/Content/VoxelMaterials/` anlegen und im prozeduralen Inselgenerator (`WormsIsland::EvalIslandDensity`) schichtweise zuweisen.

### 3.3 Audio-, Kamera- & Game-Feel-Polish
* **Ziel:** Sauberes Spielgefühl bei Explosionen, Kamerawechseln und Rundenübergängen.
* **Technische Liefergegenstände:**
  * Sanfte Kamera-Übergänge (`CameraBoom` / `ViewTargetWithBlend`) beim Wechsel auf den nächsten Wurm (`PossessNextWorm`) und optionale Projektil-Verfolgungskamera während `PostActionResolve`.
  * Sound-Hooks (via `BlueprintNativeEvent` / Audio-Component) für Explosionen, Projektil-Abschuss, Ninja-Seil-Haken, Wurm-Sprung und Voicebank-Ausrufe.

---

## 4. Ausführungsstrategie (Arbeitspakete A–E)
1. **Paket A (ModSDK & Turn-Core):** JSON-Payload-Overrides + `schemes[]`-Loader in `UWormModManagerSubsystem` + `TurnStart`/`TurnEnd` + `UWormTurnStateMachine` in `AWormGameMode` verdrahten.
2. **Paket B (Schaden, Knockback & Blocker):** `PeakFallSpeed`-Fallschaden, `FWormKnockbackPayload` / `FWormStatusPayload` auf `AWormCharacter`, `IWormSimulationBlocker` auf Würmern + Automation-Tests.
3. **Paket C (Enhanced Input & Ballistik-Parabel):** Input-Actions für Bewegung, Ninja-Seil, Jetpack/Fallschirm, Aiming und `UWormBallisticsComponent`-Zielvorschau.
4. **Paket D (Voxel-Materialien & Insel-Schichtung):** `MaterialIds` im Mesher (`SurfaceColor`, `BlastResistance`, `bAllowRopeAttach`) + `WormsBaseGame`-Material-Assets.
5. **Paket E (Minimal-HUD & Voicebanks):** C++ `UWormHUDWidget` (Delegate-gebunden), `WBP_WormHUD` und Voicebank-Audio-Hooks.

---

## 5. Arbeitspaket-Status (Stand 2026-12-07)

| Paket | Inhalt | Status |
|---|---|---|
| A | ModSDK Payload-Overrides + `schemes[]` (Safe-Clamping), Turn-States `TurnStart`/`TurnEnd`, State-Machine (`TurnStart`→`PlayerControl`→`Retreat`→`PostActionResolve`→`TurnEnd`) in `AWormGameMode`, Scheme-Timer + `PossessNextWorm()`, Tests `Worms.Turn.GameMode.FullCycle` + `Worms.Mods.Manager.OverridesAndSchemes` | [x] complete |
| B | Fallschaden (`PeakFallSpeed`), Knockback/Status auf Würmer, `IWormSimulationBlocker`, OOB-Kill-Z, Tests `Worms.Weapons.Payloads.KnockbackAndDamage` + `StatusDoT` + `Worms.Movement.FallDamage.AppliesAndEndsTurn` | [x] complete |
| C | Enhanced Input (Bewegung, Ninja-Seil, Jetpack/Fallschirm), Ballistik-Zielparabel-Vorschau | [x] complete |
| D | Voxel-Material-IDs im Mesher (`SurfaceColor`, `BlastResistance`, `bAllowRopeAttach`), `WormsBaseGame`-Material-Assets | [x] complete |
| E | `UWormHUDWidget` (C++, Delegate-gebunden), `WBP_WormHUD`, Voicebank-Hooks | [x] complete |

Bereits vorhanden aus P2/P2.2 (Grundlage für Paket A): `UWormTurnStateAim`/`Retreat`/`PostActionResolve`, `UWormTurnStateMachine` mit `RegisterState`/`FindStateByTag`/`TickComponent`, `AWormGameMode`-Timer + `EndCurrentTurn` + `PossessNextWorm`, Mod-SDK `payloadOverrides` + `schemes[]`-Parsing, Tests `Worms.Turn.Loop.TurnStartToEnd` + `Worms.Mods.Manager.LoadsExampleMod` (12/12 grün).

# Comprehensive Goal: Paket B — Physischer Schaden, Knockback, Status-Effekte & Simulation-Blocker

## Zielsetzung
Explosionen, Stürze, Statuseffekte und Wasser-/Out-of-Bounds-Eliminierungen wirken deterministisch und physisch spürbar auf `AWormCharacter`. Gleichzeitig werden getroffene bzw. fliegende Würmer sauber über `IWormSimulationBlocker` in die `PostActionResolve`-Phase der `UWormTurnStateMachine` eingebunden, sodass der nächste Zug erst startet, wenn alle Würmer wieder zur Ruhe gekommen sind.

---

## Technische Liefergegenstände (`WormsCore/Movement` & `WormsCore/Weapons`)

1. **Fallschaden & Turn-Abbruch bei Sturz (`AWormCharacter`)**
   - [x] `PeakFallSpeed` (cm/s) während `MOVE_Falling` tracken (reset bei Bodenkontakt / Ninja-Seil / Jetpack / Fallschirm)
   - [x] In `Landed()` Differenz über sicherer Fallgeschwindigkeits-Schwelle berechnen, mit `ActiveScheme->FallDamageMultiplier` skalieren und über `TakeDamage()` anwenden
   - [x] Bei erlittenem Fallschaden während des eigenen aktiven Zugs sofort ein Signal an `AWormGameMode` / `UWormTurnStateMachine` feuern, um `PlayerControl` / `Retreat` abzubrechen und in `PostActionResolve` zu wechseln

2. **Knockback-Payload & Ballistischer Wurm-Flug (`FWormKnockbackPayload` & `AWormCharacter`)**
   - [x] `FWormKnockbackPayload::Execute` so verdrahten, dass alle `AWormCharacter` im Explosionsradius (unter Berücksichtigung von Line-of-Sight / Voxel-Verdeckung oder radialem Falloff) sowohl radialen Schaden als auch einen deterministischen Launch-Impuls (`LaunchCharacter`) erhalten
   - [x] `bIsKnockedBack` / Flug-Status auf `AWormCharacter` setzen, solange der Wurm durch Explosion/Sturz in der Luft ist oder rutscht

3. **Status-Effekte (`FWormStatusPayload` & Tick/TurnEnd-Auswertung)**
   - [x] `FWormStatusPayload` (z. B. `Poison`, `Burn`) auf `AWormCharacter` als aktive Status-Liste (`TArray<FWormActiveStatus>`) speichern (inkl. `RemainingTurns` und `DamagePerTurn`)
   - [x] Auswertung der aktiven Status-Ticks in `UWormTurnStateTurnEnd` (DoT-Schaden anwenden, Restdauer dekrementieren, abgelaufene Effekte entfernen)

4. **`IWormSimulationBlocker` auf `AWormCharacter` & Out-of-Bounds-Kill-Plane**
   - [x] `IWormSimulationBlocker` auf `AWormCharacter` implementieren: `IsSimulationSettled()` gibt `false` zurück, solange der Wurm fällt, durch Knockback fliegt (`bIsKnockedBack`) oder stirbt/eliminiert wird
   - [x] Out-of-Bounds / Wasser-Eliminierung: Kill-Z-Grenze (z. B. `Z < -500.0f` unterhalb `TestIsland`) in `AWormCharacter::Tick` bzw. `FellOutOfWorld` abfangen, HP auf `0` setzen, Wurm aus der Team-Queue in `AWormGameMode` entfernen und Siegbedingung prüfen

5. **Headless Automation-Tests (`Worms.Weapons.Payloads.*` & `Worms.Movement.FallDamage.*`)**
   - [x] `Worms.Weapons.Payloads.KnockbackAndDamage`: Detonation nahe `AWormCharacter` prüft HP-Reduktion, Aufwärts-/Radial-Impuls und `IsSimulationSettled() == false` während des Flugs
   - [x] `Worms.Weapons.Payloads.StatusDoT`: Wendet `FWormStatusPayload` an, durchläuft `TurnEnd` und verifiziert periodischen Schaden + Ablauf nach `RemainingTurns`
   - [x] `Worms.Movement.FallDamage.AppliesAndEndsTurn`: Simuliert Sturz über Schwelle und prüft Fallschaden-Berechnung + Kill-Plane-Eliminierung

**Erkenntnisse (Paket B, 2026-12-07):**
- UE 5.8 `LaunchCharacter` puffert den Impuls (Pending-Launch, Consumption erst im nächsten Movement-Tick) → No-Op in Headless-Welten ohne tickende Movement. `ApplyKnockbackExplosion` setzt deshalb `MoveComp->Velocity` direkt; `LaunchCharacter` bleibt für Mode-Wechsel + `OnLaunched` (Override-Semantik → kein Doppel-Impuls)
- Payload-`Execute` (Knockback/Status) braucht gültigen `Instigator` für World-Kontext (`nullptr` → No-Op). Headless-Tests übergeben den Wurm selbst
- `IsSimulationSettled_Implementation`: `bIsKnockedBack` || `bIsFalling` || `MOVE_Falling`. Test-Hook `SetFallingForTest` setzt beide Flags (`bFalling` + `bIsFalling`)
- Fallschaden: Schwelle `SafeFallSpeed = 850` cm/s; `Damage = (Peak - Safe) * 0.05 * FallDamageMultiplier`. `OnFallDamage`-Broadcast → `HandleWormFallDamage` bricht den Zug ab
- Status: `FWormActiveStatus` (Tag + `RemainingDuration` in Sekunden + `TickDamage`); `UWormTurnStateTurnEnd::TickState` ruft `ProcessStatusEffects()` für alle Würmer auf
- OOB: Kill-Z `-500` in Tick + `CheckKillZForTest`-Hook → `Die()` → `OnDeath`/`OnDeathNative` → `HandleWormEliminated` → `RemoveWormFromQueue`
- Automation: 17/17 grün (`Automation RunTests Worms`, Exit-Code 0)

# Comprehensive Goal: Paket C — Enhanced Input, Spezial-Fortbewegung & 3D-Ballistik-Zielparabel

## Zielsetzung
Jeder Wurm (`AWormCharacter`) wird vollständig über UE5 `EnhancedInput` steuerbar: 3rd-Person-Bewegung, Springen, Aim-Mode-Kamerawechsel, Spezial-Fortbewegung (`CMOVE_NinjaRope`, `CMOVE_Jetpack`, `CMOVE_Parachute`), Waffenauswahl, Schusskraft-Aufladung und eine deterministische 3D-Zielparabel-Vorschau aus `UWormBallisticsComponent` unter identischer `1/120s`-Substep-Physik inkl. Wind- und Gravitationseinfluss.

---

## Technische Liefergegenstände (`WormsCore/Movement`, `WormsCore/Weapons` & `WormsCore/Turn`)

1. **`EnhancedInput`-Konfiguration & Input-Binding (`AWormCharacter`)**
   - [x] `EnhancedInput`-Modul in `WormsCore.Build.cs` ergänzen (falls noch nicht gelistet) und `UWormInputConfig` (`UDataAsset` mit `UInputMappingContext` + `UInputAction`-Referenzen für Move, Jump/Backflip, Look/Aim, ToggleAimMode, FireRope, RopeLengthAxis, ToggleJetpack, ToggleParachute, CycleWeapon, ChargeAndFire) anlegen
   - [x] `AWormCharacter::SetupPlayerInputComponent` mit `UEnhancedInputComponent` verdrahten und `UInputMappingContext` sauber bei `PossessedBy` / `UnPossessed` aktivieren bzw. entfernen (Hot-Seat-Wechsel darf keine hängenden Input-Bindings hinterlassen)
   - [x] Input-Sperre an `UWormTurnStateMachine` koppeln: Bewegung & Waffen-Input nur in `PlayerControl` (Aim), in `Retreat` nur Bewegung/Flucht, in `TurnStart` / `PostActionResolve` / `TurnEnd` komplett gesperrt

2. **Spezial-Fortbewegung an Input anbinden (`UWormMovementComponent` & `UWormRopeComponent`)**
   - [x] Ninja-Seil: Feuern in Blickrichtung (`FireRope`), Seillänge kontinuierlich verkürzen/verlängern (`AdjustLength`), Pendel-Schwingen über Move-Input und Lösen (`DetachRope` -> Rückkehr in `MOVE_Falling`)
   - [x] Jetpack (`CMOVE_Jetpack`): Schub-Input mit konfigurierbarem Treibstoffvorrat (`JetpackFuel`, Reset pro Zug), deaktiviert sich automatisch bei `JetpackFuel <= 0` oder Bodenkontakt
   - [x] Fallschirm (`CMOVE_Parachute`): Manueller Toggle in der Luft oder automatische Auslösung bei Überschreiten einer Fallgeschwindigkeits-Schwelle; setzt `PeakFallSpeed` für den Fallschaden zurück

3. **Waffen-Auswahl, Schusskraft-Aufladung & 3D-Zielparabel (`AWormWeaponToolBase` & `UWormBallisticsComponent`)**
   - [x] Waffen-Inventar auf `AWormCharacter` (aus `UWormModManagerSubsystem::GetAllWeaponDefinitions()` / `AWormSchemeAsset`), Umschalten via `CycleWeapon` und `EquipWeapon`
   - [x] Schusskraft-Aufladung (`CurrentChargePower` von `0.1f` bis `1.0f` während gedrückter Fire-Action; automatischer Abschuss bei `1.0f` oder Release)
   - [x] Deterministische Zielparabel-Vorschau in `UWormBallisticsComponent::PredictTrajectory(...)`: führt dieselbe `1/120s`-Substep-Integration mit `AWormGameMode::WindVelocity`, `WindInfluence` und `GravityScale` aus wie der echte Projektilflug und liefert Stützpunkte (`TArray<FVector>`) + Trefferpunkt für Debug-/Spline-Visualisierung im Aim-Modus

4. **Headless Automation-Tests (`Worms.Movement.InputAndGadgets.*` & `Worms.Weapons.Ballistics.*`)**
   - [x] `Worms.Weapons.Ballistics.PreviewMatchesFlight`: Vergleicht `PredictTrajectory()` mit der echten Projektil-Flugbahn von `AWormProjectileBase` unter Wind + Gravitation (Abweichung `< 1.0f` cm)
   - [x] `Worms.Movement.JetpackAndParachute.ModesAndFuel`: Verifiziert `CMOVE_Jetpack` Treibstoffverbrauch + Abschaltung sowie `CMOVE_Parachute` Fallgeschwindigkeits-Begrenzung & `PeakFallSpeed`-Reset
   - [x] `Worms.Turn.InputGating.RespectsTurnPhases`: Prüft, dass Waffen-Input in `Retreat` und jeglicher Input in `PostActionResolve` blockiert sind

---

# Comprehensive Goal: Paket D — Voxel-Materialien, Terrain-Schichtung & Physische Material-Regeln

## Zielsetzung
Zerstörbares 3D-Terrain (`AWormVoxelWorld` & `UWormVoxelChunkComponent`) unterscheidet visuell und physisch zwischen verschiedenen Voxel-Materialien (`UWormVoxelMaterialAsset`: Gras, Erde, Fels, unzerstörbarer Kern/Bedrock). Der asynchrone Chunk-Mesher überträgt Materialfarben (`SurfaceColor`) in das generierte `FDynamicMesh3`, während Explosionen (`ApplySphericalCrater`) und Ninja-Seil-Haken (`UWormRopeComponent::FireRope`) Materialeigenschaften (`BlastResistance`, `bAllowRopeAttach`, `Restitution`) deterministisch auswerten.

---

## Technische Liefergegenstände (`WormsCore/Voxel`, `WormsCore/Movement` & `WormsBaseGame`)

1. **Material-Registry & Lookup in `AWormVoxelWorld` (`WormsCore/Voxel`)**
   - [x] Material-Tabelle (`TMap<uint8, TObjectPtr<UWormVoxelMaterialAsset>> MaterialMap`) in `AWormVoxelWorld` hinterlegen und per `GetMaterialAsset(uint8 MaterialId)` sowie `RegisterVoxelMaterial(UWormVoxelMaterialAsset* Asset)` zugreifbar machen
   - [x] Builtin-Fallback-Defaults für Material-IDs (`0 = Air`, `1 = Grass`, `2 = Dirt`, `3 = Rock`, `4 = Bedrock`), damit auch ohne geladene DataAssets deterministische Standardwerte (`BlastResistance`, `bAllowRopeAttach`, `SurfaceColor`) greifen

2. **Prozedurale Insel-Schichtung (`WormsIsland::EvalIslandDensity` & `InitializeWorld`)**
   - [x] `WormsIsland::EvalIslandDensity` (bzw. `EvalIslandVoxel`) um Material-ID-Bestimmung erweitern:
     - Oberste Hautschicht unterhalb der Oberfläche → `Grass` (`MaterialId = 1`)
     - Mittlere Erdschicht → `Dirt` (`MaterialId = 2`)
     - Tiefere Gesteinsschicht → `Rock` (`MaterialId = 3`)
     - Unterer Sockel / Kern unterhalb einer definierten Z-Schwelle → `Bedrock` (`MaterialId = 4`, unzerstörbar, kein Seil-Haken)
   - [x] `UWormVoxelChunkComponent::InitializeFromDensityFunction` befüllt neben dem `16³` SDF-DensityField auch das `MaterialIds`-Array pro Voxel

3. **Physische Material-Auswertung bei Kratern & Ninja-Seil (`ApplySphericalCrater` & `UWormRopeComponent`)**
   - [x] **Krater-Widerstand (`BlastResistance`):** In `AWormVoxelWorld::ApplySphericalCrater` den effektiven Krater-Radius bzw. SDF-Abtrag pro Voxel anhand von `BlastResistance` skalieren (`EffectiveDamage = BaseDamage / FMath::Max(BlastResistance, 0.01f)`); bei unzerstörbarem Material (`BlastResistance >= 100.0f` oder `bIndestructible`) bleibt die Voxel-Dichte unverändert
   - [x] **Ninja-Seil-Haftung (`bAllowRopeAttach`):** Nach einem LineTrace-Treffer in `UWormRopeComponent::FireRope` den getroffenen `UWormVoxelChunkComponent` und die Voxel-Material-ID am Einschlagpunkt abfragen; falls `bAllowRopeAttach == false` (z. B. glattes Eis/Metall/Bedrock), prallt der Haken ab (`bIsRopeAttached = false`)

4. **Vertex-Color- & Material-Ausgabe im Chunk-Mesher (`FWormChunkMesherTask`)**
   - [x] `FWormChunkMesherTask` aktiviert Vertex-Colors (`EnableVertexColors()`) auf dem `FDynamicMesh3` und weist jedem Vertex anhand der umliegenden soliden Voxel-`MaterialId` die entsprechende `SurfaceColor` aus `UWormVoxelMaterialAsset` zu
   - [x] Standard-VertexColor-Material in `UWormVoxelChunkComponent` zuweisen, sodass die geschichtete Insel (Gras/Erde/Fels/Bedrock) sowohl im Editor als auch im Standalone-Build sichtbar ist

5. **BaseGame-VoxelMaterial-Assets & Headless Automation-Tests (`Worms.Voxel.Materials.*`)**
   - [x] Python-Generator-Skript (`Tools/Scripts/create_voxel_materials.py`) ausführen, um `DA_Mat_Grass`, `DA_Mat_Dirt`, `DA_Mat_Rock` und `DA_Mat_Bedrock` in `Plugins/WormsBaseGame/Content/VoxelMaterials/` anzulegen
   - [x] `Worms.Voxel.Materials.BlastResistanceAndBedrock`: Prüft, dass ein Krater `Dirt` normal abträgt, `Rock` entsprechend `BlastResistance` reduziert und `Bedrock` komplett intakt lässt
   - [x] `Worms.Voxel.Materials.RopeAttachmentFilter`: Prüft, dass `UWormRopeComponent::FireRope` an `Dirt`/`Rock` haftet (`bIsRopeAttached == true`) und an Materialien mit `bAllowRopeAttach == false` abprallt

---

# Comprehensive Goal: Paket E — Minimal-HUD (UMG), Voicebank-Modding & Audio-/Kamera-Polish

## Zielsetzung
Alle spielrelevanten Zustände (Wurm-HP, Team-Übersicht, Runden-/Retreat-Countdown, Windstärke/-richtung, gewählte Waffe, Schusskraft-Aufladung und Spielende) sind über ein entkoppeltes C++-Delegate-HUD (`UWormHUDWidget` + `WBP_WormHUD`) sichtbar. Gleichzeitig wird die Community-Modding-Pipeline um lokale OGG/WAV-Voicebanks (`UWormModManagerSubsystem`) sowie sanfte Kamera-Übergänge und Audio-Hooks (`BlueprintNativeEvent`) abgerundet, sodass **WormsMayhemUE5** als geschlossener, modbarer 3D-Artillerie-Prototyp spielbar ist.

---

## Technische Liefergegenstände (`WormsCore/UI`, `WormsModSDK`, `WormsCore/GameMode` & `WormsBaseGame`)

1. **Delegate-basiertes Minimal-HUD (`UWormHUDWidget` in `WormsCore/UI/`)**
   - [x] `UMG`, `Slate` und `SlateCore` in `WormsCore.Build.cs` ergänzen
   - [x] C++-Basisklasse `UWormHUDWidget : public UUserWidget` erstellen, die sich bei `NativeConstruct()` / `BindToGameMode(AWormGameMode*)` ausschließlich über Delegates an `AWormGameMode`, `UWormTurnStateMachine` (`OnTurnPhaseChanged`) und den aktuell possessierten `AWormCharacter` bindet (null Tick-Polling, null harte Blueprint-Abhängigkeiten)
   - [x] `BlueprintNativeEvent` Update-Hooks bereitstellen für:
     - Aktiver Wurm (Name, TeamIndex, aktuelle HP / MaxHP)
     - Runden-Phase (`CurrentPhaseTag` via `OnTurnPhaseChanged`)
     - Wind-Vektor (`WindVelocity` vom GameMode)
     - Ausgerüstete Waffe (`EquippedWeaponName`) & Schusskraft (`CurrentChargePower`)
     - Match-Ergebnis (`bMatchEnded`, `WinningTeamIndex`)
   - [x] Headless Python-Skript (`Tools/Scripts/create_hud_widget.py`) zum Erzeugen eines minimalen `WBP_WormHUD` unter `Plugins/WormsBaseGame/Content/UI/WBP_WormHUD` und Zuweisung als Default-HUD-Klasse in `AWormGameMode`

2. **Community-Voicebank-Loader (`Plugins/WormsModSDK`)**
   - [x] `FWormVoicebankManifest` & `FWormVoicebankEntry` in `WormsModSDK` definieren mit Event-Slots
   - [x] `UWormModManagerSubsystem` erweitern: `voicebanks[]` aus `Mods/*/mod.json` parsen, lokale `.wav`-Dateien via `USoundWaveProcedural` + `QueueAudio()` zur Laufzeit laden und über `GetVoicebank(VoicebankId)` + `PlayVoiceEvent(VoicebankId, EventTag, WorldContext, Location)` abspielbar machen
   - [x] `ExampleCommunityMod/mod.json` um eine Beispiel-Voicebank-Definition erweitern und gegen fehlende/korrupte Audiodateien absichern (Warning-Log statt Crash)

3. **Kamera-Übergänge & Audio-/Game-Feel-Hooks (`AWormGameMode`, `AWormCharacter` & `AWormProjectileBase`)**
   - [x] Sanfte Kamera-Übergänge bei `AWormGameMode::PossessNextWorm()` (`SetViewTargetWithBlend` auf den neuen aktiven `AWormCharacter`) sowie automatischer Reset des Aim-Zooms bei Zugwechsel
   - [x] Optionale Projektil-Kamera während `PostActionResolve`: `AWormGameMode` fokussiert abgefeuerte `AWormProjectileBase`-Instanzen während des Flugs und blendet nach Detonation + Siedlungszeit zurück auf den aktiven/nächsten Wurm
   - [x] `BlueprintNativeEvent`-Audio-/VFX-Hooks (`OnWeaponFired`, `OnProjectileDetonated`, `OnRopeAttached`, `OnWormDamaged`) an den Kern-Actors ergänzen und mit dem Voicebank-Subsystem verknüpfen

4. **Headless Automation-Tests (`Worms.UI.*` & `Worms.Mods.Voicebank.*`)**
   - [x] `Worms.UI.HUDWidget.TracksGameModeAndTurnDelegates`: Instanziiert `UWormHUDWidget` in einer Testwelt, triggert `PossessNextWorm()`, Phasenwechsel und HP-Änderung und verifiziert synchronisierte HUD-State-Properties ohne Viewport-Crash
   - [x] `Worms.Mods.Voicebank.LoadsWavAndHandlesMissingFiles`: Testet das Laden einer generierten Test-`.wav`-Datei über `UWormModManagerSubsystem` sowie graceful Fallback bei nicht-existierendem Dateipfad

---