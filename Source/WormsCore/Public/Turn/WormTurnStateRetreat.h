#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStateRetreat.generated.h"

/**
 * Retreat-Phase: Nach dem Schuss koennen sich Wuermer zurueckziehen.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="Retreat"))
class WORMSCORE_API UWormTurnStateRetreat : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStateRetreat();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;

private:
	float TimeInState = 0.0f;
};