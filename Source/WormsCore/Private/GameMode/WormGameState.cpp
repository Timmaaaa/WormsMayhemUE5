#include "GameMode/WormGameState.h"

AWormGameState::AWormGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormGameState::SetServerWind(const FVector& NewWind)
{
	ServerWindVelocity = NewWind;
}

void AWormGameState::UpdateTurnState(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, const FGameplayTag& InPhaseTag)
{
	ActiveTeamIndex = InActiveTeam;
	ActiveWormIndex = InActiveWorm;
	TurnTimeRemaining = InTurnTimeRemaining;
	CurrentPhaseTag = InPhaseTag;
}

void AWormGameState::UpdateTeamCounts(int32 InTeam0Count, int32 InTeam1Count)
{
	Team0WormCount = InTeam0Count;
	Team1WormCount = InTeam1Count;
}

void AWormGameState::UpdateServerWaterZ(float InWaterZ)
{
	ServerWaterZ = InWaterZ;
}

void AWormGameState::SetMatchResult(int32 InWinningTeam)
{
	bMatchOver = true;
	WinningTeamIndex = InWinningTeam;
	Multicast_MatchOver(InWinningTeam);
}

void AWormGameState::Multicast_SyncCraterHistory_Implementation(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii)
{
	// Client-side: receive crater data for terrain rebuild sync.
}

bool AWormGameState::Multicast_SyncCraterHistory_Validate(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii)
{
	return true;
}

void AWormGameState::Multicast_UpdateTurnState_Implementation(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag)
{
	ActiveTeamIndex = InActiveTeam;
	ActiveWormIndex = InActiveWorm;
	TurnTimeRemaining = InTurnTimeRemaining;
	CurrentPhaseTag = InPhaseTag;
}

bool AWormGameState::Multicast_UpdateTurnState_Validate(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag)
{
	return true;
}

void AWormGameState::Multicast_MatchOver_Implementation(int32 InWinningTeam)
{
	bMatchOver = true;
	WinningTeamIndex = InWinningTeam;
}

bool AWormGameState::Multicast_MatchOver_Validate(int32 InWinningTeam)
{
	return true;
}