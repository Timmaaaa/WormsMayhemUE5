#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsSuddenDeathWaterRiseTest,
	"Worms.Turn.SuddenDeathWaterRise",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsSuddenDeathWaterRiseTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// Scheme mit SuddenDeathTurnThreshold=2, WaterRisePerTurn=200.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
	Scheme->SuddenDeathTurnThreshold = 2;
	Scheme->WaterRisePerTurn = 200.0f;
	GameMode->ActiveScheme = Scheme;

	// Zwei Würmer spawnen (einer unter, einer über dem späteren Wasserpegel).
	AWormCharacter* WormLow = TestWorld->SpawnActor<AWormCharacter>();
	AWormCharacter* WormHigh = TestWorld->SpawnActor<AWormCharacter>();

	WormLow->SetActorLocation(FVector(0.0f, 0.0f, -400.0f)); // Unter KillZ.
	WormHigh->SetActorLocation(FVector(100.0f, 0.0f, 100.0f)); // Über dem Wasser.

	GameMode->RegisterWorm(WormLow, 0);
	GameMode->RegisterWorm(WormHigh, 1);

	// StartPlay initialisiert CurrentWaterZ auf KillZ (-500).
	TestEqual(TEXT("Wasserpegel initial = KillZ"), GameMode->GetCurrentWaterZ(), -500.0f);

	// Turn 1: Sudden Death noch nicht aktiv (Threshold=2).
	GameMode->StartTurnCycle();
	TestEqual(TEXT("Nach Turn 1: Sudden Death inaktiv"), GameMode->IsSuddenDeathActive(), false);

	// Turn 2: Sudden Death aktiv, Wasser steigt um 200 cm auf -300.
	GameMode->StartTurnCycle();
	TestTrue(TEXT("Nach Turn 2: Sudden Death aktiv"), GameMode->IsSuddenDeathActive());
	TestEqual(TEXT("Wasserpegel nach Turn 2 = -300"), GameMode->GetCurrentWaterZ(), -300.0f);

	// WormLow bei Z=-400 sollte eliminiert sein (ApplyDamage(9999)).
	TestEqual(TEXT("WormLow Health = 0 (unter Wasser)"), WormLow->Health, 0.0f);
	TestTrue(TEXT("WormHigh Health > 0 (über Wasser)"), WormHigh->Health > 0.0f);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING