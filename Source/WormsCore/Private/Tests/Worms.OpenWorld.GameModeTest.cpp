#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormOpenWorldGameMode.h"
#include "Movement/WormCharacter.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormOpenWorldGameModeTest,
	"Worms.OpenWorld.GameModeInitialization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormOpenWorldGameModeTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World erstellt"), World != nullptr))
	{
		return false;
	}

	AWormOpenWorldGameMode* GameMode = World->SpawnActor<AWormOpenWorldGameMode>();
	if (!TestTrue(TEXT("GameMode gespawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Chunk-Grid-Größe reduzieren für schnelle Tests.
	GameMode->ChunkGridDimensions = FIntVector(4, 4, 2);
	GameMode->IslandCount = 2;
	GameMode->IslandRadius = 1000.0f;
	GameMode->WorldSeed = 12345;

	// InitGame aufrufen (spawned VoxelWorld, Squad, Lighting).
	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// VoxelWorld vorhanden?
	TestTrue(TEXT("OpenWorld-Voxel-Welt existiert"), GameMode->OpenWorldVoxelWorld != nullptr);

	// VoxelWorld hat Chunks?
	if (GameMode->OpenWorldVoxelWorld)
	{
		const int32 ChunkCount = GameMode->OpenWorldVoxelWorld->GetChunkSpatialHash().Num();
		TestTrue(TEXT("VoxelWorld hat Chunks"), ChunkCount > 0);
		UE_LOG(LogTemp, Log, TEXT("Test: OpenWorld hat %d Chunks"), ChunkCount);
	}

	// Squad-Würmer gespawned?
	TestEqual(TEXT("3 Squad-Würmer gespawned"), GameMode->SquadWorms.Num(), 3);

	// Alle Würmer gültig?
	for (int32 i = 0; i < GameMode->SquadWorms.Num(); ++i)
	{
		TestTrue(FString::Printf(TEXT("Squad-Wurm %d gültig"), i), GameMode->SquadWorms[i] != nullptr);
	}

	// Aktiver Wurm-Index initial.
	TestEqual(TEXT("ActiveWormIndex = 0 initial"), GameMode->ActiveWormIndex, 0);

	// CycleToNextWorm: Index soll rotieren.
	GameMode->CycleToNextWorm();
	TestEqual(TEXT("CycleToNextWorm: Index = 1"), GameMode->ActiveWormIndex, 1);

	GameMode->CycleToNextWorm();
	TestEqual(TEXT("CycleToNextWorm: Index = 2"), GameMode->ActiveWormIndex, 2);

	GameMode->CycleToNextWorm();
	TestEqual(TEXT("CycleToNextWorm: Index wrappt auf 0"), GameMode->ActiveWormIndex, 0);

	// WindVelocity: Tick() einmal aufrufen damit deterministische Berechnung passiert.
	GameMode->Tick(0.016f);
	TestTrue(TEXT("WindVelocity != ZeroVector"), GameMode->WindVelocity != FVector::ZeroVector);

	// Lighting-Fallbacks: DirectionalLight vorhanden?
	bool bDirectionalLightFound = false;
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		bDirectionalLightFound = true;
		break;
	}
	TestTrue(TEXT("DirectionalLight-Fallback gespawned"), bDirectionalLightFound);

	// Cleanup.
	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormOpenWorldVoxelGenerationTest,
	"Worms.OpenWorld.VoxelGeneration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormOpenWorldVoxelGenerationTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World erstellt"), World != nullptr))
	{
		return false;
	}

	AWormOpenWorldGameMode* GameMode = World->SpawnActor<AWormOpenWorldGameMode>();
	if (!TestTrue(TEXT("GameMode gespawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Kleines Grid für schnellen Test.
	GameMode->ChunkGridDimensions = FIntVector(2, 2, 2);
	GameMode->IslandCount = 1;
	GameMode->IslandRadius = 800.0f;
	GameMode->WorldSeed = 54321;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	AWormVoxelWorld* VoxelWorld = GameMode->OpenWorldVoxelWorld;
	if (!TestTrue(TEXT("VoxelWorld existiert"), VoxelWorld != nullptr))
	{
		GameMode->Destroy();
		World->DestroyWorld(false);
		return false;
	}

	// Chunks haben SDF-Daten.
	int32 SolidChunks = 0;
	for (const TPair<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>& Pair : VoxelWorld->GetChunkSpatialHash())
	{
		UWormVoxelChunkComponent* Chunk = Pair.Value.Get();
		if (!Chunk)
		{
			continue;
		}

		// Prüfen ob Chunk solide Voxeln hat (Dichte < Threshold an irgendeiner Position).
		const FVector Center = Chunk->LocalVoxelToWorld(8, 8, 8);
		float Density = 0.0f;
		int32 MatId = 0;
		Chunk->GetVoxelDensity(8, 8, 8, Density, MatId);

		if (Density < WormsVoxel::DensitySolidThreshold)
		{
			SolidChunks++;
		}
	}

	TestTrue(TEXT("Mindestens 1 Chunk mit solidem Terrain"), SolidChunks > 0);
	UE_LOG(LogTemp, Log, TEXT("Test: %d Chunks mit solidem Terrain"), SolidChunks);

	// Cleanup.
	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormOpenWorldSquadManagementTest,
	"Worms.OpenWorld.SquadManagement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormOpenWorldSquadManagementTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World erstellt"), World != nullptr))
	{
		return false;
	}

	AWormOpenWorldGameMode* GameMode = World->SpawnActor<AWormOpenWorldGameMode>();
	if (!TestTrue(TEXT("GameMode gespawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	GameMode->ChunkGridDimensions = FIntVector(2, 2, 2);
	GameMode->IslandCount = 1;
	GameMode->WorldSeed = 99999;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// Squad-Verwaltung: CycleToNextWorm rotiert korrekt.
	const int32 SquadSize = GameMode->SquadWorms.Num();
	TestEqual(TEXT("Squad-Größe = 3"), SquadSize, 3);

	// Alle 3 Würmer einmal durchwechseln.
	for (int32 i = 0; i < 3; ++i)
	{
		TestEqual(FString::Printf(TEXT("Iteration %d: ActiveWormIndex korrekt"), i),
			GameMode->ActiveWormIndex, i % SquadSize);
		GameMode->CycleToNextWorm();
	}

	TestEqual(TEXT("Nach 3 Zyklen: Index = 0"), GameMode->ActiveWormIndex, 0);

	// Cleanup.
	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING