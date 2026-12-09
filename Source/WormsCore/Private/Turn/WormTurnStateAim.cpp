#include "Turn/WormTurnStateAim.h"
#include "Turn/WormTurnStateMachine.h"
#include "WormsCoreTags.h"

UWormTurnStateAim::UWormTurnStateAim()
{
	PhaseTag = Worms_Turn_Aim;
}

void UWormTurnStateAim::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	PhaseTag = Worms_Turn_Aim;
	TimeInState = 0.0f;

	// TODO: UI fuer Ziel- und Kraftauswahl aktivieren
}

void UWormTurnStateAim::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	// TODO: Nach Schussabgabe zu PostActionResolve transitionieren
}

void UWormTurnStateAim::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
	// TODO: UI deaktivieren
}