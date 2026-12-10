#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/BoxComponent.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormSchemeAsset.h"
#include "InputActionValue.h"
#include "WormsCoreTags.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormCharacterWalksInAimPhaseTest,
	"Worms.Movement.Character.WalksInAimPhase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormCharacterWalksInAimPhaseTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// Boden-Kollision fuer deterministisches Walking im Headless-Test
	AActor* FloorActor = TestWorld->SpawnActor<AActor>(FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	UBoxComponent* FloorBox = NewObject<UBoxComponent>(FloorActor);
	FloorBox->SetBoxExtent(FVector(5000.0f, 5000.0f, 50.0f));
	FloorBox->SetCollisionProfileName(TEXT("BlockAll"));
	FloorBox->RegisterComponent();
	FloorActor->SetRootComponent(FloorBox);
	FloorBox->SetWorldLocation(FVector(0.0f, 0.0f, 0.0f));

	AWormGameMode* GM = TestWorld->SpawnActor<AWormGameMode>();
	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>(FVector(0.0f, 0.0f, 140.0f), FRotator::ZeroRotator);
	APlayerController* PC = TestWorld->SpawnActor<APlayerController>();
	if (!TestTrue(TEXT("Actors gespawnt"), GM != nullptr && Worm != nullptr && PC != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	FString Err;
	GM->InitGame(TEXT("TestIsland"), TEXT(""), Err);
	GM->RegisterWorm(Worm, 0);
	PC->Possess(Worm);
	GM->StartNextTurn();

	TestTrue(TEXT("Phase == Aim"), GM->GetCurrentPhaseTag().MatchesTag(Worms_Turn_Aim));
	TestTrue(TEXT("MaxWalkSpeed >= 400"), Worm->GetCharacterMovement()->MaxWalkSpeed >= 400.0f);
	TestEqual(TEXT("GravityScale == 1.0f"), Worm->GetCharacterMovement()->GravityScale, 1.0f);
	TestEqual(TEXT("DefaultLandMovementMode == MOVE_Walking"),
		Worm->GetCharacterMovement()->DefaultLandMovementMode.GetValue(), MOVE_Walking);

	UCharacterMovementComponent* MoveComp = Worm->GetCharacterMovement();
	MoveComp->SetMovementMode(MOVE_Walking);
	TestTrue(TEXT("PC besitzt Wurm"), PC->GetPawn() == Worm);
	TestTrue(TEXT("CanUseMovementInput in Aim == true"), Worm->CanUseMovementInput());
	TestTrue(TEXT("CanUseFullInput in Aim == true"), Worm->CanUseFullInput());

	// Simuliere Move-Input waehrend Aim und pruefe, dass PendingMovementInputVector nicht geblockt wird
	Worm->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
	const FVector PendingInput = Worm->GetPendingMovementInputVector();
	TestTrue(TEXT("PendingMovementInputVector in Aim > 0.5"), PendingInput.X > 0.5f);

	GM->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
