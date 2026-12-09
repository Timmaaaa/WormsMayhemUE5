#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStateMachine.h"
#include "WormsCoreTags.h"

UWormTurnStateRetreat::UWormTurnStateRetreat()
{
	PhaseTag = Worms_Turn_Retreat;
}

void UWormTurnStateRetreat::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	PhaseTag = Worms_Turn_Retreat;
	TimeInState = 0.0f;

	// TODO: Bewegung zum naechsten Wurm erlauben
}

void UWormTurnStateRetreat::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	// TODO: Nach Timeout oder manueller Bestaetigung zum naechsten Wurm
}

void UWormTurnStateRetreat::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}