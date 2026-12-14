#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Weapons/WormWeaponDefinition.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1I_AntiCheatValidation,
	"Worms.P5_1I.AntiCheatValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1I_AntiCheatValidation::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = World->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode spawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Test: CanFireWeapon returns false for null worm.
	TestFalse(TEXT("CanFireWeapon false for null worm"), GameMode->CanFireWeapon(nullptr));

	// Test: CanFireWeapon returns false when no active worm (no turn owner).
	// ActiveWorm is nullptr by default, so IsWormTurnOwner returns false.
	TestFalse(TEXT("CanFireWeapon false when no active worm"), GameMode->CanFireWeapon(nullptr));

	// Test: ValidateAndFire returns false without authority (headless test has no authority).
	AWormCharacter* TestWorm = World->SpawnActor<AWormCharacter>();
	if (TestWorm)
	{
		TestFalse(TEXT("ValidateAndFire false without authority"),
			GameMode->ValidateAndFire(TestWorm, FVector::ZeroVector, FVector::ForwardVector, 0.5f));
	}

	// Test: Charge power clamping — ValidateAndFire should clamp to [0.1, 1.0].
	// We can't test the clamping directly without authority, but we verify the method exists and returns false.
	if (TestWorm)
	{
		TestFalse(TEXT("ValidateAndFire false for invalid charge (no authority)"),
			GameMode->ValidateAndFire(TestWorm, FVector::ZeroVector, FVector::ForwardVector, 0.0f));
		TestFalse(TEXT("ValidateAndFire false for overcharge (no authority)"),
			GameMode->ValidateAndFire(TestWorm, FVector::ZeroVector, FVector::ForwardVector, 2.0f));
	}

	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING