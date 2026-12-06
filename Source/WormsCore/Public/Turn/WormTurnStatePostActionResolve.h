#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStatePostActionResolve.generated.h"

/**
 * PostActionResolve-Phase: Explosionen, Schadensberechnung, Kollisionsabfrage.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="PostActionResolve"))
class WORMSCORE_API UWormTurnStatePostActionResolve : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStatePostActionResolve();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;

private:
	float TimeInState = 0.0f;
	bool bResolveComplete = false;
};