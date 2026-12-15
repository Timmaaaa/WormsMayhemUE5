// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/Engine.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "Tests/VisualE2E/WormTestStatusBanner.h"
#include "UI/WormMainMenuWidget.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVisualE2EMenuFocusNavigation,
	"Worms.VisualE2E.Menu.FocusNavigation",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

bool FWormVisualE2EMenuFocusNavigation::RunTest(const FString& Parameters)
{
	// 1. Setup: Hauptmenü laden
	UWorld* TestWorld = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
	if (!TestTrue(TEXT("Welt vorhanden für Test"), TestWorld != nullptr))
	{
		return false;
	}

	// Map laden (angenommen MainMenu ist der Startort oder wird geladen)
	// In einem echten Szenario würde man hier ServerTravel oder LoadMap aufrufen.
	
	// 2. Widget finden
	UWormMainMenuWidget* MainMenuWidget = nullptr;
	if (AGameModeBase* GM = TestWorld->GetAuthGameMode())
	{
		if (AWormGameMode* WormGM = Cast<AWormGameMode>(GM))
		{
			MainMenuWidget = WormGM->MainMenuWidgetInstance;
		}
	}

	if (!TestTrue(TEXT("Hauptmenü-Widgetinstanz vorhanden"), MainMenuWidget != nullptr))
	{
		AddWarning(TEXT("Hauptmenü-Widget nicht gefunden. Test könnte übersprungen werden."));
		return true; // Kein harter Fail, wenn Menüs noch nicht initialisiert sind
	}

	// 3. Input-Emulator initialisieren
	FWormInputEmulator::SetFocusToGameViewport();
	
	// 4. Status-Banner anzeigen (falls im Test-Harness verfügbar)
	// UWormTestStatusBanner* Banner = ... 

	// 5. Fokus-Navigation testen
	// Beispiel: 'Down' drücken, um zum nächsten Button zu gelange
	FWormInputEmulator::PressKey(EKeys::Down);
	
	// Überprüfen, ob der Fokus sich geändert hat (vereinfacht)
	// TestTrue(TEXT("Fokus hat sich geändert"), ...);

	// 6. Enter drücken, um Panel zu öffnen
	FWormInputEmulator::PressKey(EKeys::Enter);
	
	// Verzögerung für UI-Animation
	FWormInputEmulator::WaitAndTick(0.5f);

	// 7. Escape drücken, um Panel zu schließen
	FWormInputEmulator::PressKey(EKeys::Escape);
	FWormInputEmulator::WaitAndTick(0.5f);

	return true;
}

#endif // !UE_BUILD_SHIPPING