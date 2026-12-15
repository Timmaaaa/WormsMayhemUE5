// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Tests/VisualE2E/WormVisualE2ELatentCommands.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "Engine/Engine.h"

#if !UE_BUILD_SHIPPING

// Beispiel: Latent-Command-Test mit Input-Sequenz
// Zeigt wie ADD_LATENT_AUTOMATION_COMMAND in der Praxis verwendet wird

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVisualE2ELatentDemo,
	"Worms.VisualE2E.Latent.Demo",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

bool FWormVisualE2ELatentDemo::RunTest(const FString& Parameters)
{
	// Demo: Zeigt Latent-Command-Usage
	TestTrue(TEXT("Welt verfügbar"), GEngine != nullptr);

	// Hinweis: Latent-Commands würden in IMPLEMENT_COMPLEX_AUTOMATION_TEST verwendet:
	// 
	// IMPLEMENT_COMPLEX_AUTOMATION_TEST(FWormVisualE2ELatentComplex,
	//     "Worms.VisualE2E.Latent.Complex",
	//     EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
	// 
	// bool FWormVisualE2ELatentComplex::RunTest(const FString& Parameters)
	// {
	//     TestTrue(TEXT("Welt verfügbar"), GEngine != nullptr);
	//     
	//     // Füge Latent-Commands hinzu:
	//     ADD_LATENT_WAIT_FRAMES(10);
	//     ADD_LATENT_WAIT_FOR_CONDITION([]() { return true; }, 1.0f, TEXT("Demo"));
	//     
	//     return true;
	// }
	
	// Für einfache Tests: Direkte Verzögerung
	FWormInputEmulator::WaitAndTick(0.5f);

	return true;
}

#endif // !UE_BUILD_SHIPPING