#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"

UWormTurnStateMachine::UWormTurnStateMachine()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormTurnStateMachine::TransitionState(UWormTurnStateBase* NewState)
{
	if (!NewState || NewState == CurrentState)
	{
		return;
	}

	const FGameplayTag OldPhase = CurrentState ? CurrentState->PhaseTag : FGameplayTag();

	if (CurrentState)
	{
		CurrentState->OnExitState(this);
	}

	CurrentState = NewState;
	CurrentState->OnEnterState(this);

	OnTurnPhaseChanged.Broadcast(OldPhase, CurrentState->PhaseTag);
}

void UWormTurnStateMachine::TickState(float DeltaTime)
{
	if (CurrentState)
	{
		CurrentState->TickState(this, DeltaTime);
	}
}

FGameplayTag UWormTurnStateMachine::GetCurrentPhaseTag() const
{
	return CurrentState ? CurrentState->PhaseTag : FGameplayTag();
}