#pragma once

#include "Turn/WormTurnStateBase.h"
#include "WormTurnStateRealTimeBattle.generated.h"

/**
 * RealTimeBattle-Phase: Alle Teams agieren gleichzeitig ohne Runden-Timer.
 * Hebt die Runden-Warteschlange auf; Spieler/Bots feuern nach individuellen Cooldowns.
 */
UCLASS(Blueprintable, EditInlineNew, meta=(DisplayName="RealTimeBattle"))
class WORMSCORE_API UWormTurnStateRealTimeBattle : public UWormTurnStateBase
{
	GENERATED_BODY()

public:
	UWormTurnStateRealTimeBattle();

	virtual void OnEnterState(UWormTurnStateMachine* Machine) override;
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime) override;
	virtual void OnExitState(UWormTurnStateMachine* Machine) override;
};