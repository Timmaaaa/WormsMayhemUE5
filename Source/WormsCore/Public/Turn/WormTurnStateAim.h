#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStateAim.generated.h"

/**
 * Aim-Phase: Spieler waehlt Ziel und Kraft fuer den naechsten Schuss.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="Aim"))
class WORMSCORE_API UWormTurnStateAim : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStateAim();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;

private:
	float TimeInState = 0.0f;
};