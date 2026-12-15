// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "UI/WormMainMenuWidget.h"
#include "GameMode/WormGameMode.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVisualE2EMenuStartOpenWorld,
	"Worms.VisualE2E.Menu.StartOpenWorld",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

bool FWormVisualE2EMenuStartOpenWorld::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestTrue(TEXT("Welt vorhanden"), TestWorld != nullptr))
	{
		return false;
	}

	UWormMainMenuWidget* MainMenuWidget = nullptr;
	if (AGameModeBase* GM = TestWorld->GetAuthGameMode())
	{
		if (AWormGameMode* WormGM = Cast<AWormGameMode>(GM))
		{
			MainMenuWidget = WormGM->MainMenuWidgetInstance;
		}
	}

	if (!TestTrue(TEXT("Hauptmenü-Widget vorhanden"), MainMenuWidget != nullptr))
	{
		AddWarning(TEXT("Hauptmenü-Widget nicht gefunden. Test übersprungen."));
		return true;
	}

	FWormInputEmulator::SetFocusToGameViewport();

	// Navigiere zu OpenWorld (zweiter Menüpunkt nach Skirmish)
	FWormInputEmulator::PressKey(EKeys::Down);
	FWormInputEmulator::WaitAndTick(0.3f);

	// Öffne OpenWorld-Panel
	FWormInputEmulator::PressKey(EKeys::Enter);
	FWormInputEmulator::WaitAndTick(0.5f);

	// Schließe Panel
	FWormInputEmulator::PressKey(EKeys::Escape);
	FWormInputEmulator::WaitAndTick(0.5f);

	return true;
}

#endif // !UE_BUILD_SHIPPING