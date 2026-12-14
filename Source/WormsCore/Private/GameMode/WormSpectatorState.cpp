#include "GameMode/WormSpectatorState.h"

AWormSpectatorPlayerState::AWormSpectatorPlayerState()
{
	SpectatorMode = EWormSpectatorMode::FreeFly;
	ObservedWorm = nullptr;
	ObservedProjectile = nullptr;
	bSpectatorActive = false;
}

void AWormSpectatorPlayerState::SetSpectatorMode(EWormSpectatorMode NewMode)
{
	SpectatorMode = NewMode;

	// Clear observations when switching modes.
	if (NewMode != EWormSpectatorMode::FollowWorm)
	{
		ObservedWorm = nullptr;
	}
	if (NewMode != EWormSpectatorMode::FollowProjectile)
	{
		ObservedProjectile = nullptr;
	}
}

void AWormSpectatorPlayerState::SetObservedWorm(AWormCharacter* Worm)
{
	ObservedWorm = Worm;
}

void AWormSpectatorPlayerState::SetObservedProjectile(AWormProjectileBase* Projectile)
{
	ObservedProjectile = Projectile;
}

void AWormSpectatorPlayerState::MarkAsSpectator()
{
	bSpectatorActive = true;
	SpectatorMode = EWormSpectatorMode::FollowWorm;
}

bool AWormSpectatorPlayerState::CanRejoin() const
{
	// Re-Join ist erlaubt, wenn der Spieler Spectator ist.
	// GameMode prüft zusätzlich, ob das Team noch Würmer hat.
	return bSpectatorActive;
}