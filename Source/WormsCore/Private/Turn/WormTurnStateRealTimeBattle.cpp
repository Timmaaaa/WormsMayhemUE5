#include "Turn/WormTurnStateRealTimeBattle.h"
#include "Turn/WormTurnStateMachine.h"
#include "WormsCoreTags.h"

UWormTurnStateRealTimeBattle::UWormTurnStateRealTimeBattle()
{
	PhaseTag = Worms_Turn_RealTimeBattle;
}

void UWormTurnStateRealTimeBattle::OnEnterState(UWormTurnStateMachine* Machine)
{
	// Echtzeit-Modus: keine Runden-Queue, alle Spieler agieren gleichzeitig.
	// Eingabe wird nicht blockiert; IWormSimulationBlocker blockiert in Echtzeit nicht.
}

void UWormTurnStateRealTimeBattle::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	// Echtzeit-Modus: kontinuierliche Simulation, kein Turn-Ende durch Timer.
	// Match-Ende wird durch AWormGameMode::Tick überwacht (RealTimeMatchTimeRemaining).
}

void UWormTurnStateRealTimeBattle::OnExitState(UWormTurnStateMachine* Machine)
{
	// Kein Cleanup nötig; Echtzeit-Modus läuft bis Match-Ende.
}