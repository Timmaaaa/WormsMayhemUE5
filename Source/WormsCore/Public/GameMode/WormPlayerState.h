#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "WormPlayerState.generated.h"

class AWormCharacter;

/**
 * P5.1A: Per-player replicated state.
 * Repliziert Team-Zugehörigkeit, aktiven Wurm und Stats.
 */
UCLASS()
class WORMSCORE_API AWormPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AWormPlayerState();

	/** Team-Index (0 oder 1); repliziert für HUD/Farben. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Team")
	int32 TeamIndex = 0;

	/** Referenz auf den aktuell besessenen Wurm (nur für Owner gültig). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Team")
	TObjectPtr<AWormCharacter> PossessedWorm;

	/** Score des Spielers (repliziert). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 PlayerScore = 0;

	/** Anzahl verbleibender Würmer im Team. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Stats")
	int32 TeamWormCount = 0;

	/** Setzt den besessenen Wurm (nur Server-seitig). */
	void SetPossessedWorm(AWormCharacter* InWorm);

	/** Update Score. */
	void AddScore(int32 Delta);

private:
	UPROPERTY()
	TObjectPtr<AWormCharacter> CachedPossessedWorm;
};