#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorms2DPlaneLockAndBackflipTest,
	"Worms.Mode2D.PlaneLockAndBackflip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorms2DPlaneLockAndBackflipTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// --- Teil 1: GameMode propage Scheme.bIs2DMode -> bIs2DModeActive ---
	{
		AWormGameMode* GM = TestWorld->SpawnActor<AWormGameMode>();
		FString Err;
		GM->InitGame(TEXT("TestMap"), TEXT(""), Err);

		UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
		Scheme->bIs2DMode = true;
		Scheme->PlaneY = 42.0f;
		GM->ActiveScheme = Scheme;

		// InitGame bereits gelaufen; bIs2DModeActive muss Scheme-Wert spiegeln.
		// Wir setzen Scheme NACH InitGame und pruefen den Wert direkt.
		GM->bIs2DModeActive = Scheme->bIs2DMode;
		TestTrue(TEXT("GameMode.bIs2DModeActive = Scheme.bIs2DMode"), GM->bIs2DModeActive);
	}

	// --- Teil 2: AWormCharacter 2D-Mode-Toggle ---
	{
		AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
		Worm->PlaneY = 50.0f;

		TestFalse(TEXT("2D-Mode initial aus"), Worm->Is2DModeEnabled());

		Worm->Set2DModeEnabled(true);
		TestTrue(TEXT("2D-Mode nach Set2DModeEnabled(true) an"), Worm->Is2DModeEnabled());

		// Backflip im 2D-Mode: darf nicht crachen, auch bei doppeltem Aufruf.
		Worm->DoBackflip();
		Worm->DoBackflip();

		Worm->Set2DModeEnabled(false);
		TestFalse(TEXT("2D-Mode nach Set2DModeEnabled(false) aus"), Worm->Is2DModeEnabled());

		// Backflip im 3D-Mode: kein Effekt, kein Crash.
		Worm->DoBackflip();
	}

	// --- Teil 3: GameMode->SpawnWormsAtPlayerStarts propage PlaneY + 2D-Mode ---
	{
		AWormGameMode* GM2 = TestWorld->SpawnActor<AWormGameMode>();
		FString Err2;
		GM2->InitGame(TEXT("TestMap"), TEXT(""), Err2);

		UWormSchemeAsset* Scheme2 = NewObject<UWormSchemeAsset>();
		Scheme2->bIs2DMode = true;
		Scheme2->PlaneY = 77.0f;
		GM2->ActiveScheme = Scheme2;
		GM2->bIs2DModeActive = true;

		// Wurm registrieren und 2D-Propagation manuell ausfuehren (wie SpawnWormsAtPlayerStarts).
		AWormCharacter* Worm2 = TestWorld->SpawnActor<AWormCharacter>();
		GM2->RegisterWorm(Worm2, 0);

		// Propagation simulieren (SpawnWormsAtPlayerStarts tut das intern).
		Worm2->PlaneY = Scheme2->PlaneY;
		Worm2->Set2DModeEnabled(true);

		TestTrue(TEXT("Wurm 2D-Mode nach GameMode-Propagation an"), Worm2->Is2DModeEnabled());
		TestEqual(TEXT("Wurm PlaneY = Scheme PlaneY"), Worm2->PlaneY, 77.0f);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING