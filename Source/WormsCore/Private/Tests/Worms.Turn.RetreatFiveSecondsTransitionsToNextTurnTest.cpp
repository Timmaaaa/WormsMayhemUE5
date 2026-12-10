#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormSchemeAsset.h"
#include "WormsCoreTags.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormTurnRetreatFiveSecondsTest,
	"Worms.Turn.RetreatFiveSecondsTransitionsToNextTurn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormTurnRetreatFiveSecondsTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GM = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("AWormGameMode gespawnt"), GM != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GM);
	TestEqual(TEXT("Default RetreatTimeSeconds == 5.0f"), Scheme->RetreatTimeSeconds, 5.0f);
	GM->ActiveScheme = Scheme;

	FString Err;
	GM->InitGame(TEXT("TestIsland"), TEXT(""), Err);

	AWormCharacter* Worm0 = TestWorld->SpawnActor<AWormCharacter>(FVector(-200.0f, 0.0f, 200.0f), FRotator::ZeroRotator);
	AWormCharacter* Worm1 = TestWorld->SpawnActor<AWormCharacter>(FVector(200.0f, 0.0f, 200.0f), FRotator::ZeroRotator);
	GM->RegisterWorm(Worm0, 0);
	GM->RegisterWorm(Worm1, 1);

	GM->StartNextTurn();
	TestTrue(TEXT("StartNextTurn setzt Phase auf Aim"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Aim));

	// Schuss abfeuern -> Retreat
	GM->NotifyShotFired();
	TestTrue(TEXT("NotifyShotFired wechselt in Retreat"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Retreat));

	UWormTurnStateMachine* Machine = GM->GetTurnStateMachine();
	if (TestTrue(TEXT("TurnStateMachine vorhanden"), Machine != nullptr))
	{
		// Nach 4.5s noch in Retreat
		Machine->TickComponent(4.5f, LEVELTICK_All, nullptr);
		TestTrue(TEXT("Nach 4.5s noch in Retreat"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Retreat));

		// Nach weiteren 0.6s (gesamt 5.1s) -> PostActionResolve
		Machine->TickComponent(0.6f, LEVELTICK_All, nullptr);
		TestTrue(TEXT("Nach 5.1s Uebergang zu PostActionResolve"),
			GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_PostActionResolve));
	}

	GM->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
