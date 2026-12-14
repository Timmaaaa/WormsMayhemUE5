#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "GameplayTagContainer.h"
#include "WormGameState.generated.h"

class AWormCharacter;

/**
 * P5.1A: Server-authoritative GameState.
 * Repliziert Team-Queues, Windvektor, Runden-/Retreat-Timer, Active-Scheme und Match-Status.
 */
UCLASS()
class WORMSCORE_API AWormGameState : public AGameState
{
	GENERATED_BODY()

public:
	AWormGameState();

	// --- Turn State ---

	/** Index des aktiven Teams (0 oder 1). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Turn|Server")
	int32 ActiveTeamIndex = 0;

	/** Index des aktiven Wurms innerhalb des Teams. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Turn|Server")
	int32 ActiveWormIndex = 0;

	/** Verbleibende Zugzeit in Sekunden. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Turn|Server")
	float TurnTimeRemaining = 0.0f;

	/** Aktuelle Runden-Phase als GameplayTag. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Turn|Server")
	FGameplayTag CurrentPhaseTag;

	/** Anzahl begonnener Züge. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Turn|Server")
	int32 CompletedTurnCount = 0;

	// --- Wind ---

	/** Windvektor (repliziert für konsistente Ballistik). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Wind|Server")
	FVector ServerWindVelocity = FVector::ZeroVector;

	// --- Match State ---

	/** True, wenn ein Team alle Würmer verloren hat. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Match|Server")
	bool bMatchOver = false;

	/** Sieger-Team-Index (-1 = Unentschieden, 0/1 = Sieger). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Match|Server")
	int32 WinningTeamIndex = -1;

	/** Wasserpegel-Z (Sudden Death; repliziert für Sync). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Match|Server")
	float ServerWaterZ = 0.0f;

	// --- Team Queue Summary ---

	/** Anzahl verbleibender Würmer pro Team. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Match|Server")
	int32 Team0WormCount = 0;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Match|Server")
	int32 Team1WormCount = 0;

	// --- Server RPCs ---

	/** Multicast: Sync Krater-History an alle Clients (Late-Join + Delta). */
	UFUNCTION(NetMulticast, Unreliable, WithValidation)
	void Multicast_SyncCraterHistory(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii);

	/** Multicast: Sync Insel-Seed an alle Clients (Late-Join: deterministische Terrain-Rekonstruktion). */
	UFUNCTION(NetMulticast, Reliable, WithValidation)
	void Multicast_SyncIslandSeed(int32 InSeed);

	/** Multicast: Sync kompletten Krater-Log an Late-Joiner (komplette History, nicht nur Delta). */
	UFUNCTION(NetMulticast, Unreliable, WithValidation)
	void Multicast_SyncCraterLog(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness);

	/** Multicast: Update Turn-State auf Clients. */
	UFUNCTION(NetMulticast, Reliable, WithValidation)
	void Multicast_UpdateTurnState(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag);

	/** Multicast: Match-Ende verkünden. */
	UFUNCTION(NetMulticast, Reliable, WithValidation)
	void Multicast_MatchOver(int32 InWinningTeam);

	// --- Server-side helpers ---

	/** Setzt den Server-Wind (vom GameMode aufgerufen). */
	void SetServerWind(const FVector& NewWind);

	/** Update Turn-State (vom GameMode aufgerufen). */
	void UpdateTurnState(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, const FGameplayTag& InPhaseTag);

	/** Update Team-Queue-Counts. */
	void UpdateTeamCounts(int32 InTeam0Count, int32 InTeam1Count);

	/** Update Wasserpegel. */
	void UpdateServerWaterZ(float InWaterZ);

	/** Setzt Match-Ergebnis. */
	void SetMatchResult(int32 InWinningTeam);

	/** P5.1A: Sync Insel-Seed an alle Clients (vom GameMode aufgerufen). */
	void SyncIslandSeed(int32 InSeed);

	/** P5.1A: Sync kompletten Krater-Log an Late-Joiner (vom GameMode aufgerufen). */
	void SyncCraterLog(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness);

private:
	bool Multicast_SyncCraterHistory_Validate(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii);
	bool Multicast_SyncIslandSeed_Validate(int32 InSeed);
	bool Multicast_SyncCraterLog_Validate(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness);
	bool Multicast_UpdateTurnState_Validate(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag);
	bool Multicast_MatchOver_Validate(int32 InWinningTeam);
};