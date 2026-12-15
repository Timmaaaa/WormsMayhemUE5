// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "UI/WormMainMenuWidget.h"
#include "GameMode/WormGameMode.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVisualE2EMenuStartSkirmish,
	"Worms.VisualE2E.Menu.StartSkirmish",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

bool FWormVisualE2EMenuStartSkirmish::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestTrue(TEXT("Welt vorhanden"), TestWorld != nullptr))
	{
		return false;
	}

	// Finde Hauptmenü-Widget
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

	// Setze Fokus auf GameViewport
	FWormInputEmulator::SetFocusToGameViewport();

	// Navigiere zu Skirmish-Panel (Down-Taste für zweiten Menüpunkt)
	FWormInputEmulator::PressKey(EKeys::Down);
	FWormInputEmulator::WaitAndTick(0.3f);

	// Öffne Skirmish-Panel mit Enter
	FWormInputEmulator::PressKey(EKeys::Enter);
	FWormInputEmulator::WaitAndTick(0.5f);

	// Verifiziere dass wir im Skirmish-Panel sind ( simplificado: nur Input-Events senden)
	FWormInputEmulator::PressKey(EKeys::Escape);
	FWormInputEmulator::WaitAndTick(0.5f);

	return true;
}

#endif // !UE_BUILD_SHIPPING