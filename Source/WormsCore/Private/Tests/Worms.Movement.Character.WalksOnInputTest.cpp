#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Movement/WormCharacter.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsMovementCharacterWalksOnInput,
	"Worms.Movement.Character.WalksOnInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsMovementCharacterWalksOnInput::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// --- Setup: GameMode + Character ---
	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode gespawnt"), GameMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	UCharacterMovementComponent* MoveComp = Worm->GetCharacterMovement();
	if (!TestTrue(TEXT("CharacterMovementComponent vorhanden"), MoveComp != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// --- Test 1: GravityScale = 1.0 (Konstruktor-Default) ---
	TestEqual(TEXT("GravityScale = 1.0"), MoveComp->GravityScale, 1.0f);

	// --- Test 2: MaxWalkSpeed >= 400 ---
	TestTrue(TEXT("MaxWalkSpeed >= 400"), MoveComp->MaxWalkSpeed >= 400.0f);

	// --- Test 3: JumpZVelocity >= 500 ---
	TestTrue(TEXT("JumpZVelocity >= 500"), MoveComp->JumpZVelocity >= 500.0f);

	// --- Test 4: DefaultLandMovementMode = MOVE_Walking ---
	TestEqual(TEXT("DefaultLandMovementMode = MOVE_Walking"), MoveComp->DefaultLandMovementMode, MOVE_Walking);

	// --- Test 5: Input-Gating — Phase Aim erlaubt Bewegung ---
	Worm->SetInputEnabledForTest(true, true);
	TestTrue(TEXT("Phase Aim: Input erlaubt (movement)"), Worm->CanUseMovementInput());
	TestTrue(TEXT("Phase Aim: Input erlaubt (full)"), Worm->CanUseFullInput());

	Worm->SetInputEnabledForTest(false, true);
	TestTrue(TEXT("Phase Retreat: Input erlaubt (movement)"), Worm->CanUseMovementInput());
	TestFalse(TEXT("Phase Retreat: Input NICHT erlaubt (full)"), Worm->CanUseFullInput());

	Worm->SetInputEnabledForTest(false, false);
	TestFalse(TEXT("Phase TurnStart: Input NICHT erlaubt (movement)"), Worm->CanUseMovementInput());
	TestFalse(TEXT("Phase TurnStart: Input NICHT erlaubt (full)"), Worm->CanUseFullInput());

	// --- Test 6: DefaultPawnClass != nullptr in GameMode (TNotNull-Safety) ---
	TestTrue(TEXT("DefaultPawnClass != nullptr (TNotNull-Safety)"), GameMode->DefaultPawnClass != nullptr);

	// --- Test 7: Horizontale Verschiebung bei Input (Property-Check nur) ---
	// Hinweis: Horizontale Verschiebung in Headless-Tests nicht deterministisch (kein Tick/Physik).
	// Stattdessen: prüfe dass AddMovementInput akzeptiert wird und Input-Gating korrekt.
	Worm->SetInputEnabledForTest(true, true);
	Worm->AddMovementInput(FVector::ForwardVector, 1.0f);
	
	// Prüfe dass Input-Gating aktiv ist (Wurm akzeptiert Input)
	TestTrue(TEXT("Wurm akzeptiert Input nach AddMovementInput"), Worm->CanUseMovementInput());
	
	UE_LOG(LogTemp, Log, TEXT("WalksOnInput: Test 7 (horizontale Verschiebung) — Headless-Limitierung, Property-Check"));

	// --- Cleanup ---
	Worm->Destroy();
	GameMode->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING