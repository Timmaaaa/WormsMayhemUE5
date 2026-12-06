#include "Misc/AutomationTest.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateAim.h"
#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStatePostActionResolve.h"
#include "Engine/World.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormTurnStateMachineBasicTest,
	"Worms.Turn.StateMachine.BasicTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormTurnStateMachineBasicTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// StateMachine als Component auf einem Actor
	AActor* TestActor = TestWorld->SpawnActor<AActor>();
	UWormTurnStateMachine* Machine = NewObject<UWormTurnStateMachine>(TestActor);
	Machine->RegisterComponent();

	// Start-Phase: keine State
	TestTrue(TEXT("Startphase: kein CurrentState"), Machine->GetCurrentPhaseTag().IsValid() == false);

	// Transition zu Aim
	UWormTurnStateAim* AimState = NewObject<UWormTurnStateAim>(TestActor);
	Machine->TransitionState(AimState);
	TestTrue(TEXT("Nach Aim-Transition: PhaseTag gesetzt"), Machine->GetCurrentPhaseTag() == AimState->PhaseTag);
	TestTrue(TEXT("Aim-PhaseTag korrekt"), AimState->PhaseTag.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Aim"))));

	// Tick in Aim-State
	Machine->TickState(0.5f);

	// Transition zu PostActionResolve
	UWormTurnStatePostActionResolve* ResolveState = NewObject<UWormTurnStatePostActionResolve>(TestActor);
	Machine->TransitionState(ResolveState);
	TestTrue(TEXT("Nach PostActionResolve-Transition: PhaseTag gesetzt"), Machine->GetCurrentPhaseTag() == ResolveState->PhaseTag);
	TestTrue(TEXT("PostActionResolve-PhaseTag korrekt"), ResolveState->PhaseTag.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.PostActionResolve"))));

	// Tick in PostActionResolve
	Machine->TickState(1.0f);

	// Transition zu Retreat
	UWormTurnStateRetreat* RetreatState = NewObject<UWormTurnStateRetreat>(TestActor);
	Machine->TransitionState(RetreatState);
	TestTrue(TEXT("Nach Retreat-Transition: PhaseTag gesetzt"), Machine->GetCurrentPhaseTag() == RetreatState->PhaseTag);
	TestTrue(TEXT("Retreat-PhaseTag korrekt"), RetreatState->PhaseTag.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Retreat"))));

	// Tick in Retreat
	Machine->TickState(0.25f);

	// Transition zurueck zu Aim (Round-Loop)
	Machine->TransitionState(AimState);
	TestTrue(TEXT("Nach Round-Loop: wieder in Aim"), Machine->GetCurrentPhaseTag() == AimState->PhaseTag);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING