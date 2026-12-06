#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/WormTurnStateMachine.h"
#include "Movement/WormCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"

AWormGameMode::AWormGameMode()
{
	TurnStateMachine = CreateDefaultSubobject<UWormTurnStateMachine>(TEXT("TurnStateMachine"));
}

void AWormGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (ActiveScheme)
	{
		TurnTimeRemaining = ActiveScheme->TurnTimeSeconds;
	}
}

void AWormGameMode::StartPlay()
{
	Super::StartPlay();

	SetupTeamQueues();
	StartNextTurn();
}

void AWormGameMode::SetupTeamQueues()
{
	Team0Queue.Reset();
	Team1Queue.Reset();

	for (TActorIterator<AWormCharacter> It(GetWorld()); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (Worm)
		{
			if (Worm->TeamIndex == 0)
			{
				Team0Queue.Add(Worm);
			}
			else
			{
				Team1Queue.Add(Worm);
			}
		}
	}
}

void AWormGameMode::RegisterWorm(AWormCharacter* Worm, int32 InTeamIndex)
{
	if (!Worm)
	{
		return;
	}

	Worm->TeamIndex = InTeamIndex;
	if (InTeamIndex == 0)
	{
		Team0Queue.Add(Worm);
	}
	else
	{
		Team1Queue.Add(Worm);
	}
}

void AWormGameMode::StartNextTurn()
{
	TurnTimeRemaining = ActiveScheme ? ActiveScheme->TurnTimeSeconds : 45.0f;
	bTurnActive = true;
	PossessNextWorm();
}

void AWormGameMode::PossessNextWorm()
{
	const TArray<TObjectPtr<AWormCharacter>>& CurrentTeam =
		(CurrentTeamIndex == 0) ? Team0Queue : Team1Queue;

	if (CurrentTeam.IsEmpty())
	{
		return;
	}

	if (CurrentWormIndex >= CurrentTeam.Num())
	{
		CurrentWormIndex = 0;
		CurrentTeamIndex = (CurrentTeamIndex + 1) % 2;
		OnTurnEnded.Broadcast();
	}

	const TArray<TObjectPtr<AWormCharacter>>& UpdatedTeam =
		(CurrentTeamIndex == 0) ? Team0Queue : Team1Queue;

	if (UpdatedTeam.IsValidIndex(CurrentWormIndex))
	{
		AWormCharacter* NextWorm = UpdatedTeam[CurrentWormIndex].Get();
		if (NextWorm)
		{
			APlayerController* PC = GetWorld()->GetFirstPlayerController();
			if (PC)
			{
				PC->Possess(NextWorm);
			}

			ActiveWorm = NextWorm;
			OnWormPossessed.Broadcast(NextWorm);
		}
	}

	++CurrentWormIndex;
}

FGameplayTag AWormGameMode::GetCurrentPhaseTag() const
{
	return TurnStateMachine ? TurnStateMachine->GetCurrentPhaseTag() : FGameplayTag();
}