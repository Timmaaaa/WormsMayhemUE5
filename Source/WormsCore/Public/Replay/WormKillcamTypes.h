#pragma once

#include "CoreMinimal.h"
#include "WormKillcamTypes.generated.h"

class AWormCharacter;

/**
 * Section D: Action-Replay / Killcam
 *
 * Trigger-Typen für automatische Zeitlupen-Wiederholung.
 */

/** Killcam-Trigger-Typ. */
UENUM(BlueprintType)
enum class EWormKillcamTriggerType : uint8
{
	MultiKill UMETA(DisplayName = "Multi-Kill"),
	Environmental UMETA(DisplayName = "Environmental Kill"),
	FinalBlow UMETA(DisplayName = "Final Blow")
};

/** Killcam-Trigger-Event (über GameState an Clients repliziert). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormKillcamTriggerEvent
{
	GENERATED_BODY()

	/** Welcher Trigger-Typ hat den Killcam ausgelöst. */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	EWormKillcamTriggerType TriggerType = EWormKillcamTriggerType::MultiKill;

	/** Index des Killers (PlayerStateId; -1 = Environment). */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	int32 KillerPlayerStateId = -1;

	/** Index des Opfers (PlayerStateId; -1 = unknown). */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	int32 VictimPlayerStateId = -1;

	/** Anzahl Kills im Multi-Kill-Fenster (nur bei MultiKill > 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	int32 MultiKillCount = 0;

	/** Weltposition des Kills (für Kamera-Fokus). */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	FVector KillLocation = FVector::ZeroVector;

	/** Team-Index des Killers. */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	int32 KillerTeamIndex = -1;

	/** True wenn dies der letzte Kill im Match war (FinalBlow). */
	UPROPERTY(BlueprintReadOnly, Category = "Killcam")
	bool bIsFinalKill = false;

	/** Validierung für NetMulticast RPC. */
	bool IsValid() const
	{
		if (TriggerType == EWormKillcamTriggerType::MultiKill && MultiKillCount < 2)
		{
			return false;
		}
		if (TriggerType == EWormKillcamTriggerType::Environmental && KillerPlayerStateId != -1)
		{
			return false;
		}
		return true;
	}
};