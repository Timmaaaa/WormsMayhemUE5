#include "Turn/WormTurnStatePostActionResolve.h"
#include "Turn/WormTurnStateMachine.h"

UWormTurnStatePostActionResolve::UWormTurnStatePostActionResolve()
{
	PhaseTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.PostActionResolve"));
}

void UWormTurnStatePostActionResolve::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	TimeInState = 0.0f;
	bResolveComplete = false;

	// TODO: Explosionen abspielen, Schaden berechnen, Kollision pruefen
}

void UWormTurnStatePostActionResolve::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	// TODO: Nach Abschluss zu Retreat transitionieren
	if (!bResolveComplete && TimeInState > 2.0f)
	{
		bResolveComplete = true;
		// Machine->TransitionState(... Retreat ...);
	}
}

void UWormTurnStatePostActionResolve::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}