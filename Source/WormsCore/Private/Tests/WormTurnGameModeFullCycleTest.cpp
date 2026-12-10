#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

namespace
{
	FGameplayTag TurnTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(Name);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormTurnGameModeFullCycleTest,
	"Worms.Turn.GameMode.FullCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormTurnGameModeFullCycleTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode gespawnt"), GameMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Scheme mit kurzen Timern koppeln
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GameMode);
	Scheme->TurnTimeSeconds = 2.0f;
	Scheme->RetreatTimeSeconds = 0.5f;
	GameMode->ActiveScheme = Scheme;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	UWormTurnStateMachine* Machine = GameMode->GetTurnStateMachine();
	TestNotNull(TEXT("TurnStateMachine vorhanden"), Machine);

	// Komplette State-Machine registriert: TurnStart, PlayerControl(Aim), Retreat, PostActionResolve, TurnEnd, RealTimeBattle
	TestNotNull(TEXT("TurnStart-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.TurnStart"))));
	TestNotNull(TEXT("PlayerControl(Aim)-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.Aim"))));
	TestNotNull(TEXT("Retreat-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.Retreat"))));
	TestNotNull(TEXT("PostActionResolve-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.PostActionResolve"))));
	TestNotNull(TEXT("TurnEnd-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.TurnEnd"))));
	TestNotNull(TEXT("RealTimeBattle-State registriert"), Machine->FindStateByTag(TurnTag(TEXT("Worms.Turn.RealTimeBattle"))));
	TestEqual(TEXT("6 States registriert"), Machine->GetRegisteredStates().Num(), 6);

	// Turn-Zyklus starten: TurnStart -> PlayerControl (Aim)
	GameMode->StartTurnCycle();
	TestTrue(TEXT("Nach StartTurnCycle: PlayerControl aktiv"),
		Machine->GetCurrentPhaseTag() == TurnTag(TEXT("Worms.Turn.Aim")));

	// Schuss abgeben: Retreat
	GameMode->NotifyShotFired();
	TestTrue(TEXT("Nach NotifyShotFired: Retreat aktiv"),
		Machine->GetCurrentPhaseTag() == TurnTag(TEXT("Worms.Turn.Retreat")));

	// Resolve + TurnEnd + PossessNextWorm ueber oeffentlichen Pfad
	GameMode->ForceResolveAndEndTurn();
	TestTrue(TEXT("Nach ForceResolveAndEndTurn: TurnEnd aktiv"),
		Machine->GetCurrentPhaseTag() == TurnTag(TEXT("Worms.Turn.TurnEnd")));

	// Timer-Pfad: neuer Zyklus startet automatisch in PlayerControl
	GameMode->StartTurnCycle();
	TestTrue(TEXT("Neuer Zyklus: wieder PlayerControl"),
		Machine->GetCurrentPhaseTag() == TurnTag(TEXT("Worms.Turn.Aim")));

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING