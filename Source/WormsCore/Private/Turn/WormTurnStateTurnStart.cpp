#include "Turn/WormTurnStateTurnStart.h"
#include "Turn/WormTurnStateMachine.h"
#include "WormsCoreTags.h"

UWormTurnStateTurnStart::UWormTurnStateTurnStart()
{
	PhaseTag = Worms_Turn_TurnStart;
}

void UWormTurnStateTurnStart::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	PhaseTag = Worms_Turn_TurnStart;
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