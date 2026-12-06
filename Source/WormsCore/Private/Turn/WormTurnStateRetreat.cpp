#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStateMachine.h"

UWormTurnStateRetreat::UWormTurnStateRetreat()
{
	PhaseTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Retreat"));
}

void UWormTurnStateRetreat::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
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