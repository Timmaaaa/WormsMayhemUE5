#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStateTurnEnd.generated.h"

/**
 * TurnEnd-Phase: Kuerzer Uebergang am Ende einer Runde.
 * Loest den Wechsel zum naechsten Wurm aus und bereit die naechste Runde vor.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="TurnEnd"))
class WORMSCORE_API UWormTurnStateTurnEnd : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStateTurnEnd();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;

private:
	float TimeInState = 0.0f;
};