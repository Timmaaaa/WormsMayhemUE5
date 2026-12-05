#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"

AWormGameMode::AWormGameMode()
{
}

void AWormGameMode::PossessNextWorm()
{
	if (TeamQueue.IsEmpty())
	{
		return;
	}

	if (CurrentWormIndex >= TeamQueue.Num())
	{
		CurrentWormIndex = 0;
		CurrentTeamIndex = (CurrentTeamIndex + 1) % 2;
	}

	AActor* NextWorm = TeamQueue[CurrentWormIndex];
	if (NextWorm)
	{
		// Possess logic placeholder for pawn switching
	}

	CurrentWormIndex++;
}