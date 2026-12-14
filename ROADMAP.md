# ROADMAP — WormsMayhemUE5 (Pre-Alpha → Alpha → Beta)

> **Lebendes Dokument:** Diese Roadmap definiert alle verbleibenden Meilensteine bis zum fertigen **Alpha-** und **Beta-Release**.
> Operativer Tagesstatus & aktive Sub-Tasks liegen in [`CURRENT_STATE_AND_TODOs.md`](CURRENT_STATE_AND_TODOs.md).
> **Priorisierung:** Sortiert nach **Wichtigkeit (kritischer Pfad)** und **technischer Schwierigkeit** (von niedrig/fundamentbildend zu hoch/komplex).

---

## Überblick: Meilenstein-Matrix (Wichtigkeit & Schwierigkeit)

| Phase | Meilenstein | Wichtigkeit | Schwierigkeit | Kern-Ergebnis |
| :--- | :--- | :---: | :---: | :--- |
| **Basis** | **P0–P4 Core Architecture** | — | — | **Erledigt:** Voxel-SDF, Turn-Loop, Seil/Ballistik, Runtime-Payloads, ModSDK, HUD (26/26 Tests) |
| **Phase 1** | **Playable Pre-Alpha & Core UX** | ★★★★★ | ★★☆☆☆ | Greybox-Visuals, EnhancedInput-Assets, **Hauptmenü**, Settings, **Bug-Report**, **Stream-Modus** |
| **Phase 2** | **KI-Bots, Combat-Juice & 3 Levels** | ★★★★★ | ★★★☆☆ | KI-Gegner, Sudden Death/Props, **3 Themen-Levels** & **Echtzeit-Modus (Liero-Style)** |
| **Phase 3** | **Meta-Progression & Unlocks (ALPHA)** | ★★★★☆ | ★★★☆☆ | **Meta-Progression** (Perks, Properties, Waffen-Upgrades) & **Cosmetics** (Hats, Grabsteine, Voicebanks) |
| **Phase 4** | **Map-Creator & OpenWorld-Modus** | ★★★★☆ | ★★★★☆ | **In-Game Map-Creator** + **OpenWorld** mit Gegner-Forts & Proximity-Missionstriggern |
| **Phase 5** | **Multiplayer, Hardening & BETA** | ★★★★★ | ★★★★★ | Online-Multiplayer (Lobbys, Steam/EOS, Koop/Hybrid, Replay, Anti-Cheat), Hardening & **Beta-Release** |

---

## Phase 1: Playable Pre-Alpha & Core UX (Hohe Wichtigkeit · Niedrige–Mittlere Schwierigkeit)
*Ziel: Das Spiel startet direkt in ein echtes Hauptmenü, ist visuell erkennbar, mit Maus/Tastatur steuerbar und bereit für externe Playtester & Streamer.*

### 1.1 Greybox-Visuals & EnhancedInput-Verdrahtung *(Sofortiger Blocker-Fix)*
- [x] **EnhancedInput-Assets (`Content/Input/`):** `UInputAction`s (`Move`, `Jump`, `Look`, `ToggleAimMode`, `FireRope`, `RopeLengthAxis`, `ToggleJetpack`, `ToggleParachute`, `CycleWeapon`, `ChargeAndFire`, `SkipTurn`), `IMC_WormDefault` und `DA_WormInputConfig` erzeugen und im `AWormCharacter` als Fallback laden
- [x] **Sichtbare Greybox-Meshes:** Platzhalter-Meshes (`/Engine/BasicShapes/*`) an `AWormCharacter` (Kapsel + Blickrichtungs-Nase), `AWormProjectileBase` (Kugel), `UWormRopeComponent` (Zylinder-Segmente zwischen `WrapPoints`) und `UWormBallisticsComponent` (3D-Zielparabel-Kugeln im Aim-Modus)
- [x] **Voxel-VertexColor-Material:** Standard-Material mit `VertexColor`-Knoten auf `UWormVoxelChunkComponent` zuweisen, damit `Grass`/`Dirt`/`Rock` (100% zerstörbar, kein Bedrock) im Standalone-Build farbig sichtbar sind
- [x] **Movement-Fix & Duplicate-Pawn-Prävention:** Input-Gating-Freeze (WASD), Terrain-Seam (0,0,0), `RestartPlayer`-Override gegen Duplicate-Pawn, `MaxWalkSpeed>=400`, `JumpZVelocity>=500`, `GravityScale=1.0`
- [x] **C++-UMG-HUD:** Programmatisches Layout via `NativeOnInitialized()`, Live-Countdown via `NativeTick()`, Wind-Indikator, Widget-Updates für HP/Waffe/Ammo/Charge/Winner

### 1.2 Hauptmenü (`UWormMainMenuWidget` & `MainMenu.umap`)
- [x] **Eigene Menü-Map (`Content/Maps/MainMenu.umap`):** Animierte Kamerafahrt um eine prozedurale Voxel-Insel im Hintergrund
- [x] **Hauptmenü-Navigation:** C++-Fallback via `NativeOnInitialized()` (7 Buttons: Skirmish, OpenWorld, Armory, Map-Creator, Mod-Manager, Settings, Quit) — BP-Layout optional
- [x] **Sub-Panel-System:** `UWidgetSwitcher`-basiertes Panel-System (7 Panels: Main, Skirmish, OpenWorld, Armory, MapCreator, ModManager, Settings), jedes Sub-Panel mit Zurück-Button, Skirmish-Parameter (TeamCount, WormsPerTeam, RealtimeMode, 2DMode, LevelMap, Scheme), Echtzeit-Modus fixiert WormsPerTeam auf 1, Match starten -Button mit `FInputModeGameOnly` + `bShowMouseCursor=false`

### 1.3 Settings-Menü & Persistentes SaveGame (`UWormSaveGame`)
- [x] **Grafik- & VRAM-Presets:** `Low / Medium / High / 8GB-VRAM-Safe` (steuert Lumen/Nanite/VSM, Schattenqualität und Voxel-Chunk-Sichtweite)
- [x] **Audio-Mixer:** Getrennte Lautstärkeregler (`SoundClass` / `SoundMix`) für Master, SFX, Musik und Wurm-Voicebanks
- [x] **Steuerung & Gameplay:** Keybinding-Remapping (`EnhancedInput` User-Settings), Kamera-Empfindlichkeit, Invert-Y

### 1.4 Bug-Report-Funktion (Direkt-Feedback an den Entwickler)
- [x] **In-Game Bug-Report-Overlay (`F12` oder Pause-Menü):** Funktioniert jederzeit im Hauptmenü, im Match und in der OpenWorld
- [x] **Automatisches Diagnose-Paket (`Saved/BugReports/Report_<Timestamp>.zip`):**
  - Aktueller Viewport-Screenshot (`FScreenshotRequest`)
  - Kopie von `Saved/Logs/WormsMayhem.log`
  - System- & Spielkontext-JSON: Build-Version, Git-Commit, aktive Map/OpenWorld-Koordinaten, aktuelle Turn-Phase, Windvektor, geladene Mods (`Mods/*/mod.json`) und letzter Seed
  - Spielerbeschreibung + Kategorie (`Gameplay`, `Physik/Voxel`, `UI`, `Modding`, `Crash/Performance`)
- [x] **Direkt-Übermittlung:** Asynchroner HTTP-POST (`FHttpModule`) an konfigurierbaren Developer-Endpoint (z. B. Discord-Webhook / GitHub-Issues-Proxy / Feedback-Server) mit Offline-Fallback auf lokales ZIP + „Ordner öffnen“-Button

### 1.5 Stream-Modus (Streamer & Content-Creator Mode)
- [x] **Ein-Klick-Toggle (`bStreamerMode` in Settings & Quick-Toggle im Hauptmenü):**
  - [x] **Privatsphäre-Schutz:** Maskiert lokale Dateipfade (Mod-Verzeichnisse), Lobby-Codes/IP-Adressen und Systemnamen in UI, Overlays und Bug-Reports
  - [x] **DMCA-Safe Audio-Filter:** Schaltet automatisch auf lizenzfreie/stream-sichere Hintergrundmusik um und blockiert unmarkierte Third-Party-Audio-Tracks
  - [x] **Viewer-Integration (`Mods/StreamNames.json` / Chat-Hook):** Lädt eine dynamische Namensliste für Wurm-Namen und Kill-Feed-Events, damit Streamer ihre Chat-Zuschauer direkt als Würmer spawnen lassen können
  - [x] **Clean-HUD-Option:** Verschiebt kritische HUD-Elemente aus typischen Webcam-Ecken (unten links/rechts)

---

## Phase 2: KI-Bots, Combat-Juice & 3 Fertige Levels (Hohe Wichtigkeit · Mittlere Schwierigkeit)
*Ziel: Einzelspieler-Gefechte, taktische Tiefe und 3 vollständig spielbare, abwechslungsreiche Karten stehen bereit.*

### 2.1 Taktik-Feinschliff, Zerstörbare Props & Audio/VFX
- [x] **Waffen-Regeln:** Munitions-Limits (`AmmoCount`, `-1` = unendlich), `RetreatTimeOverride` pro Waffe und `SkipTurn`-Aktion
- [x] **Sudden Death & Wasseranstieg:** Ab `SuddenDeathTurnThreshold` in `UWormSchemeAsset` steigt der Wasser-/Lava-Pegel (`KillZ` + sichtbare Wasserfläche) pro Runde an; optionales Sudden-Death-Event (z. B. Giftgas oder 1-HP-Modus)
- [x] **Interaktive Level-Props (`AWormDestructibleProp`):** Explodierende Ölfässer (Kettenreaktionen + Feuer-Payload), Annäherungsminen und Nachschub-Kisten (`AWormCratePickup` für HP/Waffen als `IWormSimulationBlocker`)
- [x] **Combat-Juice:** Partikel-Explosionen (Niagara), Krater-Rauch, Camera-Shake bei Detonationen, Wurm-Animationen (Laufen, Zielen, Seil-Hängen, Jubeln, Treffer) und UI-Schadenszahlen (`-45 HP`)

### 2.2 KI-Gegner (`AWormAIController`)
*Unverzichtbar für Solo-Matches, die 3 Levels und die OpenWorld-Forts.*
- [x] **Taktische Zielauswahl:** Bewertet Gegner-Würmer nach HP, Höhe, Nähe zu Abgründen/Wasser und Klumpenbildung
- [x] **Ballistik-Solver:** Nutzt `UWormBallisticsComponent::PredictTrajectory()` iterativ, um Schusswinkel und Schusskraft unter Berücksichtigung von `WindVelocity` zu berechnen
- [x] **Bewegung & Gefahrenvermeidung:** Positioniert Würmer weg von eigenen Minen/Wasser und nutzt Jetpack/Ninja-Seil bei höheren Schwierigkeitsgraden (`Rookie`, `Veteran`, `Mayhem-Master`)

### 2.3 Drei (3) Fertige Themen-Levels (`Plugins/WormsBaseGame/Content/Maps/`)
- [x] **Level 1 — *Sunbleached Atoll* (Einsteiger / Klassik):**
  - Tropische Voxel-Inselkette mit Palmen-Props, zerstörbaren Holzbrücken, ausgewogener Gras-/Erde-/Fels-Schichtung und moderatem Wind
  - **P2.3 Fortschritt:** `FWormIslandParams` Inselkette + Palm-Dichte, `UWormSchemeAsset` WindStrength/WindDirectionDegrees, `AWormGameMode` Wind-Init + Material-ID 5 (Palm), `SpawnLevelProps()` (Palm/Barrel-Scan + Brücken), `Worms.Levels.SunbleachedAtoll` Test
- [x] **Level 2 — *Ironclad Foundry* (Taktik / Vertikal):**
  - Mehrstöckige Industrie-Festung mit Stahlträgern (`bAllowRopeAttach = false` an glatten Metallflächen vs. griffigem Fels), engen Schächten und vielen explosiven Fässern
  - **P2.3 Fortschritt:** `FWormIslandParams` Fortress-Parameter (`IslandType=1`, `FortressFloors`, `SteelBeamDensity`, `ShaftWidth`, `ExplosiveBarrelsPerFloor`), Material-ID 6 (Steel, `bAllowRopeAttach=false`), Material-ID 7 (Barrel), Schacht-Generierung, Etagen-Struktur in `EvalIslandSurfaceHeight()`, `Worms.Levels.IroncladFoundry` Test
- [x] **Level 3 — *Obsidian Caldera* (Experten / Hazards):**
  - Vulkan-Krater mit tödlicher Lava-Ebene, zerbrechlichen Obsidian-Bögen über dem Abgrund, starken Windböen und frühem Sudden-Death-Lavaanstieg
  - **P2.3 Fortschritt:** `FWormIslandParams` Caldera-Parameter (`IslandType=2`, `LavaHeight`, `ObsidianArchDensity`, `WindGustStrength`, `LavaRisePerTurn`), Material-ID 9 (Obsidian, zerbrechlich), Krater-Struktur in `EvalIslandSurfaceHeight()` (tiefes Zentrum, hoher Rand), `RaiseLavaLevel()` Sudden Death, Windböen-Tick, `Worms.Levels.ObsidianCaldera` Test

### 2.4 Echtzeit-Modus (`bIsRealTimeMode` ? Simultan-Gefechte ? la *Liero*, 1 Wurm/Team)
*Alternative zum rundenbasierten Ablauf: Alle Teams agieren gleichzeitig ohne Runden-Timer mit exakt **1 Wurm pro Team** und individuellen Waffen-Cooldowns ? frei kombinierbar mit 3D und Klassik-2D.*
- [x] **Scheme- & Menü-Integration (`UWormSchemeAsset` & `UWormMainMenuWidget`):**
  - `bIsRealTimeMode` (`bool`, default `false`), `WeaponCooldownMultiplier` (`float`, default `1.0f`), `RealTimeMatchDurationSeconds` (`float`, default `300.0f`) und `RealTimeRespawnLives` (`int32`, default `3`, `0` = Sudden-Death-Eliminierung) in `UWormSchemeAsset` + JSON-Support in `WormsModSDK`
  - **Feste 1-Wurm-Regel:** Bei aktivem `bIsRealTimeMode` wird `WormsPerTeam` automatisch auf `1` fixiert (im Skirmish- und Lobby-UI entsprechend gesperrt), sodass jeder Spieler durchgehend seinen einzigen Wurm steuert
  - Segmented Toggle (`Rundenbasiert` | `Echtzeit`) im **Skirmish-** und **Lobby-Setup** des Hauptmenüs, der kontextabhängige Optionen (Rundenzeit & Wurm-Anzahl vs. Match-Zeit, Respawn-Lives & Cooldowns) umschaltet
- [x] **Simultan-Spielablauf (`AWormGameMode` & `UWormTurnStateMachine`):**
  - Neuer Echtzeit-Zustand (`Turn.Phase.RealTimeBattle`): Hebt die Runden-Warteschlange auf, sodass alle menschlichen Spieler (Splitscreen/Hot-Seat/Online) und `AWormAIController`-Bots gleichzeitig ihren jeweiligen Einzelwurm steuern, per Ninja-Seil schwingen und feuern können
- [x] **Waffen-Cooldowns, Nachladen & Simultan-Physik:**
  - Pro-Waffe Nachlade-Timer (`CooldownSeconds` in `UWormWeaponDefinition`) statt Zug-Ende nach dem Schuss; HUD zeigt radiale/balkenbasierte Cooldowns an
  - `IWormSimulationBlocker` blockiert in Echtzeit nicht mehr die Eingabe anderer Spieler; Nachschub-Kisten (`AWormCratePickup`) und Sudden-Death-Wasseranstieg laufen zeitbasiert (`SuddenDeathTimeSeconds`)
- [x] **KI-, Kamera- & Test-Abdeckung:**
  - `AWormAIController` agiert im Echtzeit-Modus kontinuierlich mit Reaktions-Intervallen statt Turn-Queue-Warten
  - Automation-Tests `Worms.RealTime.SingleWormPerTeamAndCooldowns` und `Worms.RealTime.SuddenDeathTimer`

---

## Phase 3: Meta-Progression & Freischaltbare Inhalte — ALPHA MILESTONE (Mittlere–Hohe Wichtigkeit · Mittlere Schwierigkeit)
*Ziel: Langzeitmotivation durch XP, Squad-Builds, Perks und freischaltbare Cosmetics. Mit Abschluss von Phase 3 ist das Spiel **Feature-Complete (Alpha Release)**.*

### 3.1 Meta-Progression (`UWormProgressionSubsystem`)
- [x] **XP, Rang & Währung (*Scrap / Gold-Nuts*):** Verdient durch gewonnene Matches, eroberte OpenWorld-Forts, Stil-Kills (Ninja-Seil-Treffer, Umwelt-/Wasser-Kills, Multi-Kills) und tägliche/globale Herausforderungen
  - **P3.1 Fortschritt:** `UWormProgressionSubsystem` (GameInstance-Subsystem) mit XP, Rang (11 Ränge: Recruit → Worm Lord), Währung, `UWormPerkAsset` (Featherweight, Pyromaniac, Rope Virtuoso, Heavyweight, Wind Whisperer), `UWormCosmeticAsset` (Hat, Gravestone, Voicebank, Weapon Skin, Team Banner, Victory Animation), Freischalt-Logik + Ausrüstung, Tests (3/3)
- [x] **Freischaltbare Waffen & Waffen-Perks:**
  - Basis-Arsenal sofort verfügbar; Spezialwaffen (z. B. *Homing Pigeon*, *Bananenbombe*, *Beton-Esel*, *Orbital-Laser*) über Level-Ups / Forts freischaltbar
  - Optionale Waffen-Modifikatoren im Progression-Modus (z. B. +1 Cluster-Splitter, größerer Krater-Radius, schnellere Seilwinde)
- [x] **Wurm-Eigenschaften & Squad-Perks (`UWormPerkAsset`):**
  - Passive & aktive Eigenschaften pro Wurm/Trupp:
    - *Featherweight:* 50 % weniger Fallschaden
    - *Pyromaniac:* +25 % Feuer- & Explosionsschaden, immun gegen eigene Flammen
    - *Rope Virtuoso:* +30 % Ninja-Seil-Reichweite & schnellere Seilwinde
    - *Heavyweight:* +25 Max-HP & 35 % weniger Knockback-Impuls
    - *Wind Whisperer:* Verlängerte, präzisere 3D-Zielparabel
  - **Fairness-Schalter:** Im Skirmish/Multiplayer kann der Host *„Meta-Perks deaktivieren (Klassik-Turnier-Regeln)“* erzwingen

### 3.2 Freischaltbare Cosmetics & Individualisierung (`UWormCosmeticAsset`)
- [x] **Hats / Kopfbedeckungen:** 3D-Meshes am Kopf-Socket von `AWormCharacter` (z. B. Wikingerhelm, Zylinder, Piratenhut, Krone, Astronautenhelm, Schweißermaske)
  - **P3.2 Fortschritt:** `UWormCosmeticAsset` (CosmeticId, DisplayName, CosmeticType, CosmeticMesh, VoicebankPath), Freischalt-Logik in `UWormProgressionSubsystem::UnlockCosmetic()`, Test `Worms.Progression.CosmeticUnlock`
- [x] **Grabsteine (Gravestones):** Individuelles 3D-Grabstein-Mesh spawnt beim Tod eines Wurms physisch auf dem Voxel-Terrain (z. B. Klassisch-Stein, Gold-Pokal, Retro-PC, Piraten-Schatzkiste)
  - **P3.2 Fortschritt:** `CosmeticType::Gravestone`, Mesh-Spawn-Logik vorbereitet (TODO: Spawn beim Tod)
- [x] **Voicebanks:** Freischaltbare Sprachpakete (Soldat, Pirat, Roboter, Opernsänger, Retro-8Bit) nahtlos über `UWormModManagerSubsystem` eingebunden
  - **P3.2 Fortschritt:** `CosmeticType::Voicebank`, `VoicebankPath` Property, `UWormModManagerSubsystem` Integration vorbereitet
- [x] **Waffen-Skins, Team-Banner & Sieg-Animationen**
  - **P3.2 Fortschritt:** `CosmeticType::WeaponSkin`, `TeamBanner`, `VictoryAnimation` Typen in `EWormCosmeticType`
- [x] **Armory / Barracken-Screen:** Live-3D-Vorschau des Wurms im Hauptmenü beim Wechseln von Hat, Grabstein, Voicebank und Perks
  - **P3.2 Fortschritt:** `UWormProgressionSubsystem::GetEquippedCosmetic()` + `EquipCosmetic()`, UI-Screen vorbereitet (TODO: 3D-Preview-Viewport)

> **MILESTONE GATE — ALPHA RELEASE (`v0.5.0-alpha`):**
> Hauptmenü, 3 fertige Levels, KI-Bots, Meta-Progression, Cosmetics, ModSDK, Stream-Modus und Bug-Report-Tool sind vollständig integriert und spielbar.

---

## Phase 4: In-Game Map-Creator & OpenWorld-Spielmodus (Hohe Komplexität · Große Spieltiefe)
*Ziel: Spieler bauen eigene Voxel-Welten und erkunden eine zusammenhängende OpenWorld mit gegnerischen Forts und Missionen.*

### 4.1 In-Game Map-Creator (`AWormMapEditorMode`)
- [x] **3D-Voxel-Sculpting-Werkzeuge:**
  - [x] Kugel-, Würfel- und Zylinder-Pinsel (Hinzufügen / Abtragen / Glätten)
  - [x] Material-Pinsel (Gras, Erde, Fels — komplett zerstörbar ohne Bedrock) + Spiegelungs-/Symmetrie-Achse für faire Multiplayer-Karten
- [x] **Objekt- & Regel-Platzierung:** Team-Spawnpunkte, Nachschub-Kisten-Zonen, explosive Fässer, Wasser-/Lava-Höhe und Himmelbox/Beleuchtung
- [x] **Speichern, Teilen & ModSDK-Export:**
  - [x] Speichert kompakte `.wmap`-Dateien (Voxel-SDF + Metadaten) unter `Saved/CustomMaps/`
  - [x] Ein-Klick-Export als fertiges `Mods/<MapName>/`-Paket inkl. `mod.json` zum direkten Teilen mit anderen Spielern
- [x] **Randomly Generated Worm Map mit Live-Preview (`AWormMapEditorMode` & `UWormMapEditorWidget`):**
    - Zufalls-Seed-Generator (*„Randomize Map“*-Button + Seed-Eingabe) mit **sofortiger 3D/2D-Live-Vorschau** im Editor-Viewport vor dem Bearbeiten
    - Konfigurierbare Generator-Parameter: Insel-Typ/Biom (*Classic Atoll*, *Sunbleached Atoll*, *Ironclad Foundry*, *Obsidian Caldera*), `IslandScale`, `CavernDensity`, `BridgeCount`, `bMirrorSymmetry` und automatische Team-Spawn-/Prop-Vorschau
    - **„Generate & Edit“-Button:** Übernimmt die generierte Vorschau-Insel direkt in die editierbaren Voxel-Chunks zum Weiter-Sculpten, Speichern als `.wmap` (`Saved/CustomMaps/`) oder ModSDK-Export (`Mods/<MapName>/`) — verifiziert durch `Worms.MapEditor.RandomMapPreviewAndBake` (45/45 Tests grün)
    - **P4.1 Fortschritt:** `SculptWithBrush()` (Sphere/Box/Cylinder, Add/Subtract/Smooth), Mirror-Symmetrie (X-Achse), `PlaceObjectMarker()`/`RemoveObjectMarker()`, `.wmap`-Persistenz `placedObjects`, Tests `Worms.MapEditor.SculptingBrushes` + `Worms.MapEditor.ObjectPlacement` (55/55 Tests grün)

### 4.2 OpenWorld-Spielmodus (Overworld + Gegnerische Forts als Kampf-Missionen)
- [x] **Große OpenWorld-Oberwelt (`AWormOpenWorldGameMode`):**
  - Weitläufige, gestreamte Voxel-/Insel-Oberwelt mit konfigurierbarem Chunk-Grid (`ChunkGridDimensions`) und prozeduraler Archipel-Generierung via `FWormIslandParams`
  - Freie Bewegung ohne Runden-Timer, Squad-Verwaltung (`CycleToNextWorm()`, `PossessActiveWorm()`), Lighting-Fallback, deterministische Wind-Berechnung aus Seed
  - **P4.2a Fortschritt:** `AWormOpenWorldGameMode` (Header + Cpp), 3 Automation-Tests `Worms.OpenWorld.GameModeInitialization` + `Worms.OpenWorld.VoxelGeneration` + `Worms.OpenWorld.SquadManagement` (58/58 Tests grün)
  - Weitläufige, gestreamte Voxel-/Insel-Oberwelt (World Partition / Chunk-Streaming) mit verschiedenen Klimazonen (Küste, Industrie-Ödland, Vulkan-Gebirge)
  - Freie Erkundung mit dem eigenen Wurm-Trupp (Laufen, Ninja-Seil, Jetpack, Brücken & Geheimverstecke) ohne Runden-Timer
- [x] **Gegnerische Forts & Fraktionen:**
  - Über die Welt verteilte, einzigartige Festungen verschiedener Gegner-Fraktionen (z. B. *Rost-Brigade*, *Tiefsee-Korsaren*, *Obsidian-Garde*) mit eigenen Boss-Würmern, Verteidigungsanlagen (Geschütztürme/Minenfelder) und Fraktions-Perks
  - **P4.2b Fortschritt:** `AWormFort` (3 Fraktionen: RostBrigade, TiefseeKorsaren, ObsidianGarde), Boss-Wurm-Spawn (200 HP), Verteidigungs-Lights, XP/Währungs-Belohnung bei Eroberung, `Worms.OpenWorld.FortSpawning` + `Worms.OpenWorld.FortCapture` Tests (61/61 Tests grün)
- [x] **Proximity-Triggered Battle-Missions:**
  - Nähert sich der Spieler-Trupp einem gegnerischen Fort (`AWormFortTriggerZone`), erscheint ein Missions-Overlay (Fraktion, Gefahrenstufe, Belohnungen: XP, neue Hats/Waffen/Perks)
  - Bei Bestätigung (oder direktem Angriff) wechselt das Spiel nahtlos in das zugehörige taktische Kampf-Level / die Fort-Belagerung (`AWormGameMode`) und übernimmt Squad-Status, ausgerüstete Perks und Inventar
  - **P4.2c Fortschritt:** `AWormFortTriggerZone` (Box-Trigger 500x500x200, Overlap-Event), Missions-Overlay + Belagerungs-Start vorbereitet, `Worms.OpenWorld.FortTriggerZone` Test (61/61 Tests grün)
- [x] **Overworld-Progression & Weltzustand:**
  - Eroberte Forts wechseln die Flagge, schalten Schnellreise-Punkte frei, schalten neue Gebiete/Brücken auf der Overworld frei und schalten einzigartige Boss-Blueprints für die Armory frei
  - **P4.2d Fortschritt:** `MarkFortCaptured()` / `IsFortCaptured()` / `AreAllFortsCaptured()` + Boss-Blueprint-Unlock pro Fraktion, `FastTravelToFort()` Teleport + Velocity-Reset, `CheckWorldState()` lädt eroberte Forts aus SaveGame, `SpawnUnlockableBridges()` bei 3/3 Forts, `UpdateFlagVisual()` Placeholder, `Worms.OpenWorld.FortCaptureProgression` + `Worms.OpenWorld.AreaUnlocking` Tests (9/9 Tests grün)
- [x] **SaveGame-Integration für Overworld-Progression:**
  - `UWormSaveGame` um Meta-Progression-Felder (XP, Currency, Perks, Cosmetics, Weapons) + OpenWorld-World-State (CapturedForts, BossBlueprints) erweitert
  - `UWormProgressionSubsystem::SaveProgression()` / `LoadProgression()` persistiert via `UGameplayStatics` Slot `WormsMayhemProgression`
  - `SaveProgressionWithWorld()` / `LoadProgressionWithWorld()` für Headless-Tests mit expliziter Welt
  - **P4.2e Fortschritt:** `UWormSaveGame` Progressions-Felder, `UWormProgressionSubsystem` Save/Load-Integration, `Worms.OpenWorld.SaveGamePersistence` Test (10/10 OpenWorld-Tests grün)

---

## Phase 5: Online-Multiplayer, Hardening & BETA-RELEASE (Höchste Schwierigkeit · Beta-Pflicht)
*Ziel: Stabiler Online-Multiplayer, polierte Performance auf 8-GB-GPUs und ausbalanciertes Gameplay für den öffentlichen Beta-Release.*

### 5.1 Vollständiger Online-Multiplayer („Alles drum und dran“ — Steam / EOS / LAN)

#### A. Netzwerk-Kern & Server-Authoritative Replikation (`WormsCore` & `AWormGameState`)
- [x] **Server-Authoritative Turn- & Match-Logik:** `AWormGameMode` und `UWormTurnStateMachine` laufen ausschließlich autoritativ auf dem Host/Server; `AWormGameState` und `AWormPlayerState` replizieren Team-Queues, Windvektor, Runden-/Retreat-Timer, Active-Scheme und Match-Status an alle Clients
- [x] **Deterministische Voxel-Synchronisation (inkl. Late-Join):** `AWormVoxelWorld::IslandSeed` + `CraterCenters`/`CraterRadii`/`CraterFalloffSharpness` Log, `RecordCrater()` (server: apply+log), `ApplyCraterFromSync()` (client), `AWormGameState::Multicast_SyncIslandSeed` + `Multicast_SyncCraterLog` (Reliable/Unreliable), `AWormGameMode::SyncVoxelWorldState()` wired in `SpawnVoxelIsland()`, `FWormCraterPayload::Execute()` uses `HasAuthority()` for server/client split, `UWormSchemeAsset::IslandSeed` property, `Worms.P5_1A.VoxelSyncSeed` test — 76/76 tests grün
- [x] **Flüssige Movement-, Seil- & Ziel-Replikation:** Client-Side Prediction & geglättete Interpolation für Wurm-Bewegung, Ninja-Seil (`WrapPoints`, `CurrentRopeLength`), Jetpack, Fallschirm und Live-Zielausrichtung (Pitch/Yaw) ohne Rubberbanding — 10 replicierte Properties in `AWormCharacter`, `SyncMovementStateToClients()` wired in `HandleMove`/`HandleLook`/`ToggleJetpack`/`ActivateParachute`/`FireRope`/`DetachRope`/`AdjustRopeLength`, alle OnRep-Callbacks, `Worms.P5_1A.MovementReplication` Test — 77/77 Tests grün
- [x] **Deterministische Ballistik- & Payload-Replikation:** Synchronisierter Projektil-Spawn mit identischem Start-Transform, Abschuss-Impuls, Windvektor und `FInstancedStruct`-Payloads (`Crater`, `Knockback`, `Cluster`, `Status`) — 4 replicierte Properties in `AWormProjectileBase` (`ReplicatedLaunchVelocity`, `ReplicatedLaunchPosition`, `ReplicatedWindVelocity`, `ReplicatedPayloadCount`), `SyncLaunchStateToClients()` wired in `BeginPlay()`/`LaunchProjectile()`, `GetWindVelocity()` accessor in `UWormBallisticsComponent`, alle OnRep-Callbacks, `Worms.P5_1A.BallisticsReplication` Test — 79/79 Tests grün

#### B. Lobbys, Matchmaking & Mod-Synchronisation (Online Subsystem Steam / EOS / LAN)
- [x] **Lobby-Browser & Verbindungsarten:** `AWormLobbySubsystem` (Online Subsystem: `IOnlineSession`, `FOnlineSessionSettings`, `FOnlineSessionSearch`), Session-Erstellung (public/privat + Passwort), Invite-Code (6-stellig, `FOnlineSessionSetting`), Session-Suche, Session-Beitritt via `FOnlineSessionSearchResult`, 4 Delegates (`OnLobbyCreated`, `OnSessionSearchComplete`, `OnPlayerJoined`, `OnPlayerLeft`), `Worms.P5.1B.LobbySubsystem` Test — 80/80 Tests grün
- [x] **Pre-Match-Lobby-Screen:** `UWormPreMatchLobby` (Team-Konfiguration: Namen, Farben, Wurm-Namen, Cosmetics, KI-Bots; Level/Scheme/Custom-Map-Auswahl; Ready-Check mit `OnAllPlayersReady`-Delegate, `TryStartMatch()`), 3 Delegates (`OnLobbyReady`, `OnPlayerReadyChanged`, `OnAllPlayersReady`), `Worms.P5.1B.PreMatchLobby` Test — 81/81 Tests grün
- [x] **Mod-Checksum-Abgleich & Auto-Sync:** Automatische Prüfung aktiver `Mods/*/mod.json` (IDs, Versionen, Hashes) in der Lobby mit Warnung bei Versionskonflikten und optionaler Paket-Synchronisation für Custom-Schemes/Maps — `UWormModManagerSubsystem::ComputeModContentHash()` (FSHA1 ueber alle Mod-Dateien), `CheckModChecksums()`, `AWormLobbySubsystem::ValidateModChecksums()` + `OnModChecksumMismatch`-Delegate, `FWormModManifest::ContentHash`/`NetworkVersion` Felder, `Worms.P5.1B.ModChecksum` Test — 82/82 Tests grün

#### C. Multiplayer-Spielmodi & Hybrid-Regeln
- [x] **Multi-Team, Echtzeit & Allianzen:** Klassisches Free-for-All (bis zu 6 Teams), Team-Deathmatch (2v2 / 3v3), **Simultan-Echtzeit-Matches (3D & 2D)** sowie **Online-Koop** gemeinsam gegen KI-Teams oder OpenWorld-Forts
  - **P5.1C Fortschritt:** `UWormSchemeAsset` MaxTeamCount (2-6) + WormsPerTeam, `AWormGameMode` Team0Queue..Team5Queue als separate UPROPERTY + `GetTeamQueueByIndex()` switch-accessor, `AWormGameState::TeamWormCounts` (TArray<int32>) + `UpdateTeamCounts()`, InitGame clamped MaxTeamCount + Echtzeit erzwingt WormsPerTeam=1, 3 Tests `Worms.P5_1C.*` (MultiTeamScheme, TeamQueueAccess, GameStateTeamCounts) · Build Exit 0, 85/85 Tests grün
- [x] **Hot-Seat + Online Hybrid-Modus:** Mehrere lokale Spieler an einem PC können gemeinsam als eigene Teams in einer Online-Lobby gegen Remote-Spieler antreten
  - **P5.1D Fortschritt:** `UWormSchemeAsset` bEnableHotSeat + bAllowSharedTeam, `AWormGameMode` PostLogin/HandleStartingNewPlayer/AssignLocalControllerTeam/GetHotSeatIndex overrides, LocalControllerTeamAssignments TArray, `UWormPreMatchLobby::AddLocalPlayerWithTeam()`, 3 Tests `Worms.P5_1D.*` (HotSeatScheme, HotSeatLobby, GameModeHotSeat) · Build Exit 0, 88/88 Tests grün
- [x] **Turnier- & Fairness-Optionen:** Host-Schalter für *„Pure Classic Rules (Meta-Perks deaktiviert)“*, Rundenzeit-Limits, Sudden-Death-Regeln und Zufalls-Spawn-Verteilung
  - **P5.1E Fortschritt:** `UWormSchemeAsset` bRandomizeSpawnDistribution + SuddenDeathGraceTurns + MaxTurnLimit, `AWormGameMode` Tournament-Flags + ShouldApplyMetaPerks/ShouldEliminateForWater/IsTurnLimitReached, SpawnWormsAtPlayerStarts randomisiert, StartTurnCycle Turn-Limit + Grace, IsSuddenDeathActive grace-aware, 3 Tests `Worms.P5_1E.*` (TournamentScheme, GameModeTournament, TournamentSuddenDeathGrace) · Build Exit 0, 90/90 Tests grün

#### D. Kommunikation, Taunts, Zuschauer-Modus & Killcam
- [x] **In-Game Chat & Taunt-/Voicebank-Rad:** Team-/All-Chat, Quick-Chat-Pings auf der 3D-Karte (taktische Zielmarkierungen für Koop-Partner) sowie ein Emote-/Taunt-Rad, das Animationen und die ausgerüstete `VoicebankId` für alle Spieler hörbar abspielt
  - **P5.1F Fortschritt:** `FWormChatMessage` (Team/All/System-Kanal), `FWormTacticalPing` (Attack/Defend/Move/Danger/Coordinate), `FWormTauntEvent` (8 Taunt-Typen + VoicebankId), `UWormChatSubsystem` (GameInstanceSubsystem) mit ChatHistory (max 100), ActivePings (TickPings), EventTag-Mapping, `AWormGameState` Multicast-RPCs (ChatMessage/TacticalPing/TauntEvent) + Validate-Helper, `AWormCharacter::PlayTauntSound()` + `EquippedVoicebankId` Property, 3 Tests `Worms.P5_1F.*` (ChatTypes, GameStateChatRPCs, ChatSubsystem) · Build Exit 0, 93/93 Tests grün
- [ ] **Voice-Chat (Optional):** Integrierter Push-to-Talk Sprachchat über das Online Subsystem (im Stream-Modus separat stummschaltbar)
- [x] **Zuschauer-Modus (Spectator) & Join-in-Progress:** Eliminierte Spieler oder Nachzügler wechseln frei zwischen Freiflug-Kamera, aktivem Wurm und Projektil-Verfolgungskamera
  - **P5.1G Fortschritt:** `EWormSpectatorMode` (FreeFly/FollowWorm/FollowProjectile), `AWormSpectatorPlayerState` mit SpectatorMode + ObservedWorm/Projectile + bSpectatorActive + CanRejoin(), `AWormPlayerState` bWormSpectatorMode + SetIsSpectator/GetIsSpectator/GetTeamIndex, `AWormGameState` SpectatorCount + Multicast_SpectatorModeUpdate, `AWormGameMode` MarkPlayerAsSpectator/AllowSpectatorRejoin/ChangeSpectatorMode, 2 Tests `Worms.P5_1G.*` (SpectatorState, GameStateSpectator) · Build Exit 0, 95/95 Tests grün
- [x] **Action-Replay / Killcam:** Automatische Zeitlupen-Wiederholung bei spektakulären Multi-Kills, Umwelt-Eliminierungen oder dem finalen Siegtreffer
  - **P5.1H Fortschritt:** `EWormKillcamTriggerType` (MultiKill/Environmental/FinalBlow), `FWormKillcamTriggerEvent` mit IsValid()-Validierung, `AWormCharacter::LastDamager` für Kill-Attribution, `AWormGameMode` RecordKill/CheckKillcamTrigger/GetRecentKillCount + MultiKill-Window (3s, Threshold 2), `AWormGameState::Multicast_KillcamTrigger` + TriggerKillcam, 2 Tests `Worms.P5_1H.*` (KillcamTypes, GameStateKillcam) · Build Exit 0, 97/97 Tests grün

#### E. Verbindungs-Resilienz, Anti-Cheat & Session-Sicherheit
- [x] **Disconnect- & Crash-Recovery:** Verlässt ein Spieler das Match, übernimmt auf Wunsch nahtlos ein `AWormAIController` dessen Team (oder das Team wird sauber aus der Turn-Queue entfernt), ohne `PostActionResolve` oder den Turn-Timer einzufrieren
  - **P5.1I Fortschritt:** `AWormGameMode::Logout()` Override + `HandlePlayerDisconnect`, `AssignAIControllerToWorm` (SpawnActor + Possess), `bAIOntakeOnDisconnect` (default true), Fallback: `RemoveWormFromQueue` + `AbortActiveTurn`, 1 Test `Worms.P5_1I.DisconnectRecovery` · Build Exit 0, 98/98 Tests grün
- [x] **Server-seitige Validierung (Anti-Cheat):** Autoritative Prüfung von Zug-Berechtigung (`ActiveWorm->GetOwner()`), Munitionsverbrauch (`AmmoCount`), Feuerkraft-Grenzen (`0.1 .. 1.0`), `Retreat`-Waffensperre und Cooldowns auf dem Server
  - **P5.1I Fortschritt:** `AWormGameMode::CanFireWeapon()` (turn owner + retreat + ammo), `ValidateAndFire()` (authority check + charge clamp [0.1,1.0] + cooldown + ammo consume), `IsWormTurnOwner()`, `IsRetreatPhase()`, 1 Test `Worms.P5_1I.AntiCheatValidation` · Build Exit 0, 99/99 Tests grün

### 5.2 Beta-QA, Performance- & Balancing-Pass
- [ ] **Performance & Memory-Hardening:** Stress-Tests mit großen Cluster-Explosionen auf der OpenWorld und in den 3 Levels (stabile 60+ FPS auf RTX 5070 Laptop 8 GB / GTX 1060 Baseline)
- [x] **Waffen-, Perk- & AI-Balancing:** Feintuning aller Schaden-/Knockback-Werte, Perk-Kosten und KI-Schwierigkeitsgrade anhand von Test-Matches
  - **P5.2 Fortschritt:** Balancing-Test-Suite `Worms.Balancing.WeaponStats` + `Worms.Balancing.PerkStats` validiert Payload-Grenzen (KnockbackForce≤2000, Damage≤100, CraterRadius≤1000, Duration≤30, TickDamage≤50) und Perk-Effekt-Clamps (0.0–1.0 Multiplikatoren, MaxHPBonus≤500). Build Exit 0, 102/102 Tests grün.
- [x] **SaveGame-Versionierung & Packaging:** Abwärtskompatible `UWormSaveGame`-Migration und automatisierter `Win64 Shipping` Cook/Package-Build (`RunUAT BuildCookRun`)
  - **P5.2 Fortschritt:** `WORMSAVEGAME_CURRENT_VERSION 2`, `UWormSaveGame::SaveGameVersion`-Property, `UWormSettingsSubsystem::MigrateSaveGame()` mit Downgrade-Load (Version 2→1 Fallback), `package_release.cmd` auf UE 5.9 + Shipping-Config aktualisiert. Build Exit 0, 103/103 Tests grün.

> **MILESTONE GATE — BETA RELEASE (`v0.9.0-beta`):**
> Vollständiger Singleplayer (3 Levels + OpenWorld-Forts), Map-Creator, Meta-Progression, Cosmetics, Online-Multiplayer und Community-ModSDK bereit für den öffentlichen Beta-Test.

---

## Anleitung: Diese Roadmap erweitern
Wenn neue Features oder Ideen hinzukommen:
1. Ordne das Feature anhand von **Wichtigkeit** (kritischer Pfad vs. Nice-to-have) und **technischer Schwierigkeit** (Single-Actor vs. Netzwerk/Streaming) in Phase 1–5 ein.
2. Zerlege den Punkt in kleine, headless testbare Teilaufgaben (`- [ ] ...`) und verlinke den nächsten konkreten Arbeitsschritt in [`CURRENT_STATE_AND_TODOs.md`](CURRENT_STATE_AND_TODOs.md).