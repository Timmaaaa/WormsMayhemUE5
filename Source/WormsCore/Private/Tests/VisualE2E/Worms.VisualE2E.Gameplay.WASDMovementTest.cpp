// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "Movement/WormCharacter.h"
#include "GameMode/WormGameMode.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVisualE2EGameplayWASDMovement,
	"Worms.VisualE2E.Gameplay.WASDMovement",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

bool FWormVisualE2EGameplayWASDMovement::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestTrue(TEXT("Welt vorhanden"), TestWorld != nullptr))
	{
		return false;
	}

	// Finde aktiven Wurm
	AWormCharacter* ActiveWorm = nullptr;
	if (AGameModeBase* GM = TestWorld->GetAuthGameMode())
	{
		if (AWormGameMode* WormGM = Cast<AWormGameMode>(GM))
		{
			ActiveWorm = WormGM->GetActiveWorm();
		}
	}

	if (!TestTrue(TEXT("Aktiver Wurm vorhanden"), ActiveWorm != nullptr))
	{
		AddWarning(TEXT("Kein aktiver Wurm. Test übersprungen (Match nicht gestartet)."));
		return true;
	}

	// Setze Fokus auf GameViewport für Input
	FWormInputEmulator::SetFocusToGameViewport();

	// Speichere Startposition
	FVector StartPos = ActiveWorm->GetActorLocation();

	// Emuliere W-Taste (vorwärts)
	FWormInputEmulator::PressKey(EKeys::W, 0.5f);
	FWormInputEmulator::WaitAndTick(0.2f);

	// Emuliere A-Taste (links)
	FWormInputEmulator::PressKey(EKeys::A, 0.3f);
	FWormInputEmulator::WaitAndTick(0.2f);

	// Emuliere D-Taste (rechts)
	FWormInputEmulator::PressKey(EKeys::D, 0.3f);
	FWormInputEmulator::WaitAndTick(0.2f);

	// Emuliere Space (Springen)
	FWormInputEmulator::PressKey(EKeys::SpaceBar, 0.1f);
	FWormInputEmulator::WaitAndTick(0.5f);

	// Verifiziere dass Position sich geändert hat (vereinfacht)
	FVector EndPos = ActiveWorm->GetActorLocation();
	float DistanceMoved = FVector::Dist2D(StartPos, EndPos);

	TestTrue(TEXT("Wurm hat sich bewegt (Dist2D > 50cm)"), DistanceMoved > 50.0f);

	return true;
}

#endif // !UE_BUILD_SHIPPING