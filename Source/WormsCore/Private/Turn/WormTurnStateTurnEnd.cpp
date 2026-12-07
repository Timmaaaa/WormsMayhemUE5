#include "Turn/WormTurnStateTurnEnd.h"
#include "Turn/WormTurnStateMachine.h"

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
}

void UWormTurnStateTurnEnd::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}