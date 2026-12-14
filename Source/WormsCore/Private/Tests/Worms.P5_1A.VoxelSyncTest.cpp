#include "Misc/AutomationTest.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "GameMode/WormGameMode.h"
#include "GameMode/WormGameState.h"
#include "Turn/WormSchemeAsset.h"
#include "Engine/World.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsVoxelSyncSeedTest, "Worms.P5_1A.VoxelSyncSeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsVoxelSyncSeedTest::RunTest(const FString& Parameters)
{
	// 1. VoxelWorld spawnen (World via CreateWorld, wie MultiplayerTest).
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	FVector SpawnLoc = FVector::ZeroVector;
	FRotator SpawnRot = FRotator::ZeroRotator;
	AWormVoxelWorld* VoxelWorld = World->SpawnActor<AWormVoxelWorld>(AWormVoxelWorld::StaticClass(), SpawnLoc, SpawnRot);
	if (!TestTrue(TEXT("VoxelWorld spawned"), VoxelWorld != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// 2. IslandSeed testen.
	VoxelWorld->IslandSeed = 42424;
	TestEqual(TEXT("IslandSeed gesetzt"), VoxelWorld->IslandSeed, 42424);

	// 3. Krater-Log testen.
	VoxelWorld->RecordCrater(FVector(100.0f, 200.0f, 300.0f), 150.0f, 1.0f);
	TestEqual(TEXT("KraterLog.Count == 1"), VoxelWorld->CraterCenters.Num(), 1);
	TestEqual(TEXT("KraterRadii.Count == 1"), VoxelWorld->CraterRadii.Num(), 1);
	TestEqual(TEXT("KraterFalloff.Count == 1"), VoxelWorld->CraterFalloffSharpness.Num(), 1);
	
	float ExpectedX = 100.0f;
	float ActualX = static_cast<float>(VoxelWorld->CraterCenters[0].X);
	TestEqual(TEXT("KraterCenter.X"), ActualX, ExpectedX);
	
	float ExpectedRadius = 150.0f;
	float ActualRadius = VoxelWorld->CraterRadii[0];
	TestEqual(TEXT("KraterRadius"), ActualRadius, ExpectedRadius);

	VoxelWorld->RecordCrater(FVector(500.0f, 600.0f, 700.0f), 200.0f, 0.8f);
	TestEqual(TEXT("KraterLog.Count == 2 nach 2. Krater"), VoxelWorld->CraterCenters.Num(), 2);

	// Cleanup.
	VoxelWorld->Destroy();
	World->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING