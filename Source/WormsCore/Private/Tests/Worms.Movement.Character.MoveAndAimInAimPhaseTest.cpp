#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Engine.h"
#include "InputActionValue.h"
#include "WormsCoreTags.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormCharacterMoveAndAimInAimPhaseTest,
	"Worms.Movement.Character.MoveAndAimInAimPhase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormCharacterMoveAndAimInAimPhaseTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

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
	TestTrue(TEXT("PC besitzt Wurm"), PC->GetPawn() == Worm);

	// 1. HandleMove (W -> +Y -> Vorwaerts X; D -> +X -> Rechts Y)
	PC->SetControlRotation(FRotator::ZeroRotator);
	Worm->ConsumeMovementInputVector();
	Worm->HandleMove(FInputActionValue(FVector2D(0.0f, 1.0f)));
	const FVector ForwardInput = Worm->ConsumeMovementInputVector();
	TestTrue(TEXT("W (MoveAxis.Y=1) erzeugt +X Vorwaerts-Input"), ForwardInput.X > 0.5f);

	Worm->HandleMove(FInputActionValue(FVector2D(1.0f, 0.0f)));
	const FVector RightInput = Worm->ConsumeMovementInputVector();
	TestTrue(TEXT("D (MoveAxis.X=1) erzeugt +Y Rechts-Input"), RightInput.Y > 0.5f);

	// 2. 2D-Modus: A/D bewegt entlang X
	Worm->Set2DModeEnabled(true);
	Worm->HandleMove(FInputActionValue(FVector2D(1.0f, 0.0f)));
	const FVector Input2D = Worm->ConsumeMovementInputVector();
	TestTrue(TEXT("2D-Modus: D bewegt entlang +X"), Input2D.X > 0.5f);
	Worm->Set2DModeEnabled(false);

	// 3. HandleLook: Yaw-Rotation (im Headless-Test ohne ULocalPlayer ueber Actor-Fallback)
	PC->UnPossess();
	Worm->SetTurnInputEnabled(true, true);
	const FRotator StartRot = Worm->GetActorRotation();
	Worm->HandleLook(FInputActionValue(FVector2D(3.0f, 2.0f)));
	const FRotator AfterLookRot = Worm->GetActorRotation();
	TestTrue(TEXT("HandleLook aendert Yaw"), !FMath::IsNearlyEqual(AfterLookRot.Yaw, StartRot.Yaw, 0.01f));

	// 4. SetAimMode: schaltet bAimMode und Trajectory-Preview um
	TestFalse(TEXT("Initial nicht im AimMode"), Worm->IsAimMode());
	Worm->SetAimMode(true);
	TestTrue(TEXT("Nach RMB im AimMode"), Worm->IsAimMode());
	Worm->SetAimMode(false);
	TestFalse(TEXT("Nach erneutem RMB AimMode aus"), Worm->IsAimMode());

	GM->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
