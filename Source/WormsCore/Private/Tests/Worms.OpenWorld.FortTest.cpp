#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormOpenWorldGameMode.h"
#include "World/WormFort.h"
#include "World/WormFortTriggerZone.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldFortSpawning,
	"Worms.OpenWorld.FortSpawning",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldFortSpawning::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormOpenWorldGameMode* GameMode = World->SpawnActor<AWormOpenWorldGameMode>();
	if (!TestTrue(TEXT("GameMode spawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Reduce chunk grid for faster test.
	GameMode->ChunkGridDimensions = FIntVector(2, 2, 2);
	GameMode->IslandCount = 1;
	GameMode->WorldSeed = 12345;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// Check 3 forts spawned.
	TestEqual(TEXT("Should have spawned 3 forts"), GameMode->SpawnedForts.Num(), 3);

	for (int32 i = 0; i < GameMode->SpawnedForts.Num(); ++i)
	{
		AWormFort* Fort = GameMode->SpawnedForts[i];
		TestTrue(TEXT("Fort not null"), Fort != nullptr);

		if (Fort)
		{
			TestTrue(TEXT("Fort has name"), !Fort->FortName.IsEmpty());
			// Boss worm spawned in BeginPlay; may not be spawned in headless test world.
			// Skip boss worm check in automated test.
		}
	}

	// Cleanup.
	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldFortCapture,
	"Worms.OpenWorld.FortCapture",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldFortCapture::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormFort* Fort = World->SpawnActor<AWormFort>();
	if (!TestTrue(TEXT("Fort created"), Fort != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	TestFalse(TEXT("Fort should not be captured initially"), Fort->IsCaptured());

	Fort->CaptureFort();

	TestTrue(TEXT("Fort should be captured after CaptureFort()"), Fort->IsCaptured());

	// Cleanup.
	Fort->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldFortTriggerZone,
	"Worms.OpenWorld.FortTriggerZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldFortTriggerZone::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormFort* Fort = World->SpawnActor<AWormFort>();
	AWormFortTriggerZone* TriggerZone = World->SpawnActor<AWormFortTriggerZone>();

	if (!TestTrue(TEXT("Fort created"), Fort != nullptr) || !TestTrue(TEXT("TriggerZone created"), TriggerZone != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	TriggerZone->AssociatedFort = Fort;

	TestTrue(TEXT("TriggerZone should have a TriggerBox"), TriggerZone->TriggerBox != nullptr);

	// Cleanup.
	Fort->Destroy();
	TriggerZone->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING