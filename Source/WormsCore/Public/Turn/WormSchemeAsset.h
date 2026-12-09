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
	float RetreatTimeSeconds = 10.0f;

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
};