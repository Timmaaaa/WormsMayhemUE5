#include "Turn/WormTurnStateTurnStart.h"
#include "Turn/WormTurnStateMachine.h"

UWormTurnStateTurnStart::UWormTurnStateTurnStart()
{
	PhaseTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnStart"));
}

void UWormTurnStateTurnStart::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	TimeInState = 0.0f;
}

void UWormTurnStateTurnStart::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;
}

void UWormTurnStateTurnStart::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}