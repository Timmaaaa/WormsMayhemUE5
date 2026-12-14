#include "GameMode/WormPlayerState.h"
#include "Movement/WormCharacter.h"

AWormPlayerState::AWormPlayerState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormPlayerState::SetPossessedWorm(AWormCharacter* InWorm)
{
	CachedPossessedWorm = InWorm;
	PossessedWorm = InWorm;
}

void AWormPlayerState::AddScore(int32 Delta)
{
	PlayerScore += Delta;
}

void AWormPlayerState::SetIsSpectator(bool bInSpectator)
{
	bWormSpectatorMode = bInSpectator;
}