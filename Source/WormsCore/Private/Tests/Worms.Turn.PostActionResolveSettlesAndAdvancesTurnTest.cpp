#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Weapons/WormProjectileBase.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/IWormSimulationBlocker.h"
#include "EngineUtils.h"
#include "WormsCoreTags.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormTurnPostActionResolveSettlesTest,
	"Worms.Turn.PostActionResolveSettlesAndAdvancesTurn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormTurnPostActionResolveSettlesTest::RunTest(const FString& Parameters)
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
	Scheme->RetreatTimeSeconds = 1.0f;
	GM->ActiveScheme = Scheme;

	FString Err;
	GM->InitGame(TEXT("TestIsland"), TEXT(""), Err);

	// Boden-Kollision fuer MOVE_Walking (ohne Boden wechselt FindFloor sofort zu MOVE_Falling)
	AActor* FloorActor = TestWorld->SpawnActor<AActor>(FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	UBoxComponent* FloorBox = NewObject<UBoxComponent>(FloorActor);
	FloorBox->SetBoxExtent(FVector(5000.0f, 5000.0f, 50.0f));
	FloorBox->SetCollisionProfileName(TEXT("BlockAll"));
	FloorBox->RegisterComponent();
	FloorActor->SetRootComponent(FloorBox);
	FloorBox->SetWorldLocation(FVector(0.0f, 0.0f, 0.0f));

	AWormCharacter* Worm0 = TestWorld->SpawnActor<AWormCharacter>(FVector(-200.0f, 0.0f, 140.0f), FRotator::ZeroRotator);
	AWormCharacter* Worm1 = TestWorld->SpawnActor<AWormCharacter>(FVector(200.0f, 0.0f, 140.0f), FRotator::ZeroRotator);
	if (Worm0 && Worm0->GetCharacterMovement())
	{
		Worm0->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		Worm0->SetFallingForTest(false);
	}
	if (Worm1 && Worm1->GetCharacterMovement())
	{
		Worm1->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		Worm1->SetFallingForTest(false);
	}
	GM->RegisterWorm(Worm0, 0);
	GM->RegisterWorm(Worm1, 1);

	GM->StartNextTurn();
	// StartNextTurn spawnt ggf. eine fallende Airdrop-Crate (IWormSimulationBlocker) — fuer den Settle-Test entfernen
	for (TActorIterator<AActor> It(TestWorld); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor && Actor != Worm0 && Actor != Worm1 && Actor->GetClass()->ImplementsInterface(UWormSimulationBlocker::StaticClass()))
		{
			Actor->Destroy();
		}
	}
	AWormCharacter* FirstWorm = GM->GetActiveWorm();
	TestTrue(TEXT("Start in Aim"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Aim));

	// Projektil spawnen und detonieren -> muss sich selbst zerstoeren
	AWormProjectileBase* Proj = TestWorld->SpawnActor<AWormProjectileBase>(FVector(0.0f, 0.0f, 300.0f), FRotator::ZeroRotator);
	if (TestTrue(TEXT("Projektil gespawnt"), Proj != nullptr))
	{
		Proj->Detonate(FVector(0.0f, 0.0f, 250.0f));
		TestTrue(TEXT("Detoniertes Projektil ist PendingKill/Invalid"), !IsValid(Proj));
	}

	// Schuss -> Retreat (1s) -> PostActionResolve (0.25s settle) -> TurnEnd -> naechster Zug (Aim)
	GM->NotifyShotFired();
	TestTrue(TEXT("In Retreat"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Retreat));

	UWormTurnStateMachine* Machine = GM->GetTurnStateMachine();
	Machine->TickComponent(1.1f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Nach Retreat in PostActionResolve"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_PostActionResolve));

	// Resolve settle (0.3s) -> avanciert automatisch zu TurnEnd -> StartNextTurn (Aim, naechster Wurm)
	Machine->TickComponent(0.3f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Nach Resolve automatisch in naechster Aim-Phase"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Aim));
	TestNotEqual(TEXT("Naechster Wurm aktiv"), GM->GetActiveWorm(), FirstWorm);

	// 10s Hard-Timeout-Test: Wurm faellt endlos -> nach 0.3s noch in PostActionResolve, nach 10.0s erzwungenes TurnEnd -> Aim
	if (Worm1 && Worm1->GetCharacterMovement())
	{
		Worm1->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	GM->NotifyShotFired();
	Machine->TickComponent(1.1f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Timeout-Test: In PostActionResolve"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_PostActionResolve));
	Machine->TickComponent(0.3f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Timeout-Test: Nach 0.3s noch in PostActionResolve"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_PostActionResolve));
	Machine->TickComponent(10.0f, LEVELTICK_All, nullptr);
	TestTrue(TEXT("Timeout-Test: Nach 10s Hard-Timeout in Aim-Phase"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Aim));

	GM->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
