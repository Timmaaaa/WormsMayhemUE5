#include "Turn/WormTurnStateAim.h"
#include "Turn/WormTurnStateMachine.h"

UWormTurnStateAim::UWormTurnStateAim()
{
	PhaseTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Aim"));
}

void UWormTurnStateAim::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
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