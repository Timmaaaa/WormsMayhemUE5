#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsRealTimeSuddenDeathTimer,
	"Worms.RealTime.SuddenDeathTimer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsRealTimeSuddenDeathTimer::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode gespawnt"), GameMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Scheme mit Echtzeit-Modus + kurzem Sudden-Death-Timer.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GameMode);
	Scheme->bIsRealTimeMode = true;
	Scheme->RealTimeMatchDurationSeconds = 10.0f;
	Scheme->SuddenDeathTimeSeconds = 5.0f;
	GameMode->ActiveScheme = Scheme;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	TestTrue(TEXT("Echtzeit-Modus aktiv"), GameMode->bIsRealTimeModeActive);
	TestEqual(TEXT("Match-Time initialisiert"), GameMode->RealTimeMatchTimeRemaining, 10.0f);
	TestEqual(TEXT("Sudden-Death-Time initialisiert"), GameMode->RealTimeSuddenDeathTimeRemaining, 5.0f);
	TestFalse(TEXT("Sudden-Death initial inaktiv"), GameMode->bRealTimeSuddenDeathActive);

	// Tick-Simulation: Timer decrementieren lassen.
	GameMode->Tick(1.0f);
	TestEqual(TEXT("Nach 1s Tick: Match-Time = 9s"), GameMode->RealTimeMatchTimeRemaining, 9.0f);
	TestEqual(TEXT("Nach 1s Tick: Sudden-Death-Time = 4s"), GameMode->RealTimeSuddenDeathTimeRemaining, 4.0f);

	// Sudden-Death-Trigger: Timer auf 0 setzen und ticken.
	GameMode->RealTimeSuddenDeathTimeRemaining = 0.0f;
	GameMode->Tick(0.1f);
	TestTrue(TEXT("Sudden-Death aktiv nach Timer-Abfall"), GameMode->bRealTimeSuddenDeathActive);

	// Wasseranstieg-Logik testen (100cm alle 2s).
	float WaterZBefore = GameMode->GetCurrentWaterZ();
	GameMode->Tick(2.0f);
	float WaterZAfter = GameMode->GetCurrentWaterZ();
	TestTrue(TEXT("Wasserpegel steigt nach 2s Sudden-Death"), WaterZAfter > WaterZBefore);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING