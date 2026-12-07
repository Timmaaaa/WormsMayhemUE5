#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStateTurnStart.generated.h"

/**
 * TurnStart-Phase: Kuerzer Uebergang am Anfang einer Runde.
 * Initialisiert Timer-Zustand und weckt die aktiven Wuermer auf.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="TurnStart"))
class WORMSCORE_API UWormTurnStateTurnStart : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStateTurnStart();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;

private:
	float TimeInState = 0.0f;
};