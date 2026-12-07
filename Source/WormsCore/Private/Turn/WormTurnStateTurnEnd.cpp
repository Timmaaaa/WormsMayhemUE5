#include "Turn/WormTurnStateTurnEnd.h"
#include "Turn/WormTurnStateMachine.h"
#include "Movement/WormCharacter.h"
#include "EngineUtils.h"

UWormTurnStateTurnEnd::UWormTurnStateTurnEnd()
{
	PhaseTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnEnd"));
}

void UWormTurnStateTurnEnd::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	TimeInState = 0.0f;
}

void UWormTurnStateTurnEnd::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	// Evaluate status effects (DoT damage, duration ticks) on all worms once per turn end.
	if (UWorld* World = Machine->GetWorld())
	{
		for (TActorIterator<AWormCharacter> It(World); It; ++It)
		{
			if (AWormCharacter* Worm = *It)
			{
				Worm->ProcessStatusEffects();
			}
		}
	}
}

void UWormTurnStateTurnEnd::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}