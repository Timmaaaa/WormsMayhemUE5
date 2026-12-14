#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WormSchemeAsset.generated.h"

UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormSchemeAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turn")
	float TurnTimeSeconds = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turn")
	float RetreatTimeSeconds = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float GravityScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float FallDamageMultiplier = 1.0f;

	// --- P5.2: Sudden Death & Wasseranstieg ---

	/** Turn-Index (0-basiert, zaehlt pro begunnem Zug), ab dem Sudden Death waehrend TurnStart aktiv wird. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turn|SuddenDeath")
	int32 SuddenDeathTurnThreshold = 10;

	/** Wasseranstieg pro Zug in cm, sobald Sudden Death aktiv ist. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Turn|SuddenDeath")
	float WaterRisePerTurn = 150.0f;

	// --- P5.3: 2D-Modus ---

	/** Aktiviert den klassischen 2D-Modus (Y-Plane-Lock, Seitenkamera). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2D|Mode")
	bool bIs2DMode = false;

	/** Y-Koordinate der 2D-Spiellebene (Wuermer/Projektil bleiben auf dieser Y-Ebene). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2D|Mode")
	float PlaneY = 0.0f;

	/** Kammerabstand der 2D-Seitenkamera (Laenge des Camera-Booms). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2D|Mode")
	float CameraDistance2D = 1800.0f;

	// --- P2.3: Level-Definition ---

	/** Windstaerke (cm/s) — wird in AWormGameMode::InitGame auf WindVelocity-multipliziert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float WindStrength = 0.0f;

	/** Windrichtung in Grad (0=+X, 90=+Y, 180=-X, 270=-Y). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float WindDirectionDegrees = 0.0f;

	// --- P2.3 Level 1: Sunbleached Atoll (Tropen-Inselkette) ---

	/** Anzahl Inseln der Inselkette (1 = Einzelinsel, >1 = Archipel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Atoll")
	int32 IslandCount = 1;

	/** Abstand zwischen Insel-Zentren (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Atoll")
	float IslandSpacing = 2400.0f;

	/** Varianz der Insel-Höhen (cm) — für Hügelketten. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Atoll")
	float HeightVariance = 80.0f;

	/** Palm-Häufigkeit (0..1) — Anteil der Gras-Oberfläche mit Palm-Props. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Atoll")
	float PalmDensity = 0.3f;

	/** Anzahl zerstörbarer Holzbrücken zwischen Inseln. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Atoll")
	int32 BridgeCount = 0;

	// --- P2.3 Level 2: Ironclad Foundry (Industrie-Festung) ---

	/** Insel-Typ: 0=Natuerlich (Tropeninsel), 1=Industrie-Festung (Ironclad Foundry). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 IslandType = 0;

	/** Anzahl Etagen der Industrie-Festung (Level 2: 3-4 Stockwerke). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 FortressFloors = 3;

	/** Dichte der Stahltraeger (0..1, hoeher = mehr Traeger). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float SteelBeamDensity = 0.4f;

	/** Schacht-Breite in Voxeln (Level 2: enge senkrechte Schachte). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 ShaftWidth = 2;

	/** Explosive Fässer pro Etag (Level 2: viele explodierende Props). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	int32 ExplosiveBarrelsPerFloor = 5;

	// --- P2.3 Level 3: Obsidian Caldera (Vulkan-Krater) ---

	/** Lava-Höhe in cm (Level 3: tödliche Lava-Ebene im Krater). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LavaHeight = -300.0f;

	/** Obsidian-Bogen-Dichte (0..1, hoeher = mehr zerbrechliche Bögen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float ObsidianArchDensity = 0.3f;

	/** Windböen-Stärke (cm/s, Level 3: starke plötzliche Windstöße). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float WindGustStrength = 200.0f;

	/** Sudden-Death-Lava-Anstieg pro Turn (cm, Level 3: früher + schneller). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level")
	float LavaRisePerTurn = 250.0f;

	// --- P2.4: Echtzeit-Modus (Liero-Style, 1 Wurm/Team) ---

	/** Aktiviert den Echtzeit-Modus: alle Teams agieren gleichzeitig ohne Runden-Timer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealTime|Mode")
	bool bIsRealTimeMode = false;

	/** Cooldown-Multiplikator für Waffen im Echtzeit-Modus (1.0 = normale Cooldowns). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealTime|Mode")
	float WeaponCooldownMultiplier = 1.0f;

	/** Gesamtdauer eines Echtzeit-Matches in Sekunden (Standard: 300s = 5 Minuten). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealTime|Mode")
	float RealTimeMatchDurationSeconds = 300.0f;

	/** Respawn-Lives pro Wurm im Echtzeit-Modus (0 = Sudden-Death-Eliminierung). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealTime|Mode")
	int32 RealTimeRespawnLives = 3;

	/** Sudden-Death-Zeit in Sekunden im Echtzeit-Modus (nach dieser Zeit wird das Wasser schneller steigen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RealTime|Mode")
	float SuddenDeathTimeSeconds = 120.0f;

	// --- P3.1: Meta-Perks Fairness-Schalter ---

	/** Deaktiviert Meta-Perks (Klassik-Turnier-Regeln; Host kann erzwingen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	bool bDisableMetaPerks = false;

	// --- P5.1C: Multi-Team-Konfiguration ---

	/** Maximale Team-Anzahl (2-6; Standard: 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Teams")
	int32 MaxTeamCount = 2;

	/** Würmer pro Team (Standard: 3; Echtzeit-Modus erzwingt 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Teams")
	int32 WormsPerTeam = 3;

	// --- P5.1A: Voxel-Synchronisation ---

	/** Insel-Seed für deterministische Terrain-Rekonstruktion auf Clients (Multiplayer). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level|Network")
	int32 IslandSeed = 1337;

	// --- P5.1D: Hot-Seat + Online Hybrid-Modus ---

	/** Aktiviert Hot-Seat-Modus: mehrere lokale Controller an einem PC koennen gemeinsam spielen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Hybrid")
	bool bEnableHotSeat = false;

	/** Erlaubt lokalen Spielern, sich ein Team zu teilen (Shared-Team statt eigenem Team). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Hybrid")
	bool bAllowSharedTeam = false;

	// --- Tournament: Fairness-Optionen ---

	/** Zufällige Spawn-Verteilung: Würmer werden zufällig auf der Insel platziert statt in Team-Clustern. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Tournament")
	bool bRandomizeSpawnDistribution = false;

	/** Sudden-Death-Verzögerung in Zügen (nach Threshold bevor Wasser steigt; 0 = sofort). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Tournament")
	int32 SuddenDeathGraceTurns = 0;

	/** Maximale Rundenzeit-Limits (0 = deaktiviert; nach dieser Zugzahl erzwingt Match-Ende). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Match|Tournament")
	int32 MaxTurnLimit = 0;
};