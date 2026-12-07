#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"

UWormTurnStateMachine::UWormTurnStateMachine()
{
	PrimaryComponentTick.bCanEverTick = true;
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

void UWormTurnStateMachine::RegisterState(UWormTurnStateBase* State)
{
	if (State && !RegisteredStates.Contains(State))
	{
		RegisteredStates.Add(State);
	}
}

UWormTurnStateBase* UWormTurnStateMachine::FindStateByTag(const FGameplayTag& PhaseTag) const
{
	for (const TObjectPtr<UWormTurnStateBase>& State : RegisteredStates)
	{
		if (State && State->PhaseTag.MatchesTag(PhaseTag))
		{
			return State.Get();
		}
	}
	return nullptr;
}

void UWormTurnStateMachine::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CurrentState)
	{
		CurrentState->TickState(this, DeltaTime);
	}
}