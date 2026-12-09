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
};