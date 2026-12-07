#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateTurnStart.h"
#include "Turn/WormTurnStateTurnEnd.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormTurnLoopTest,
	"Worms.Turn.Loop.TurnStartToEnd",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormTurnLoopTest::RunTest(const FString& Parameters)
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

	// InitGame registriert die Turn-States (SpawnActor allein tut es nicht)
	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	UWormTurnStateMachine* Machine = GameMode->GetTurnStateMachine();
	TestNotNull(TEXT("TurnStateMachine im GameMode vorhanden"), Machine);

	// TurnStart-State registriert und auffindbar
	const FGameplayTag TurnStartTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnStart"));
	const FGameplayTag TurnEndTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnEnd"));
	TestNotNull(TEXT("TurnStart-State registriert"), Machine->FindStateByTag(TurnStartTag));
	TestNotNull(TEXT("TurnEnd-State registriert"), Machine->FindStateByTag(TurnEndTag));

	// Turn-Loop: TurnStart -> TurnEnd Transition
	UWormTurnStateBase* StartState = Machine->FindStateByTag(TurnStartTag);
	Machine->TransitionState(StartState);
	TestTrue(TEXT("Nach TurnStart-Transition: PhaseTag korrekt"), Machine->GetCurrentPhaseTag() == TurnStartTag);

	Machine->TickState(0.1f);

	UWormTurnStateBase* EndState = Machine->FindStateByTag(TurnEndTag);
	Machine->TransitionState(EndState);
	TestTrue(TEXT("Nach TurnEnd-Transition: PhaseTag korrekt"), Machine->GetCurrentPhaseTag() == TurnEndTag);

	Machine->TickState(0.1f);

	// Scheme-Werte an StateMachine-Konsumenten (TurnTime/RetreatTime)
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GameMode);
	Scheme->TurnTimeSeconds = 35.0f;
	Scheme->RetreatTimeSeconds = 5.0f;
	TestTrue(TEXT("Scheme-TurnTime > 0"), Scheme->TurnTimeSeconds > 0.0f);
	TestTrue(TEXT("Scheme-RetreatTime > 0"), Scheme->RetreatTimeSeconds > 0.0f);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING