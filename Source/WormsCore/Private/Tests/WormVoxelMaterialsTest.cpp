#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormVoxelMaterialAsset.h"
#include "Voxel/WormIslandGenerator.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVoxelBlastResistanceTest,
	"Worms.Voxel.Materials.BlastResistanceAndBedrock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormVoxelBlastResistanceTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Island generieren mit Material-IDs.
	WormsIsland::FWormIslandParams Params;
	Params.IslandRadius = 400.0f;
	Params.PeakHeight = 100.0f;

	VoxelWorld->InitializeWorld([&](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& Chunk)
	{
		Chunk.InitializeFromDensityFunction([&](const FVector& WorldPos)
		{
			return WormsIsland::EvalIslandDensity(WorldPos, Params);
		});
	});

	// Ein Material-Registry mit Test-Assets anlegen.
	UWormVoxelMaterialAsset* GrassMat = NewObject<UWormVoxelMaterialAsset>(GetTransientPackage());
	GrassMat->MaterialId = 1;
	GrassMat->BlastResistance = 0.2f;
	GrassMat->bAllowRopeAttach = true;
	VoxelWorld->RegisterVoxelMaterial(GrassMat);

	UWormVoxelMaterialAsset* BedrockMat = NewObject<UWormVoxelMaterialAsset>(GetTransientPackage());
	BedrockMat->MaterialId = 4;
	BedrockMat->BlastResistance = 100.0f;
	BedrockMat->bAllowRopeAttach = false;
	VoxelWorld->RegisterVoxelMaterial(BedrockMat);

	// Builtin-Defaults prüfen.
	TestTrue(TEXT("Grass BlastResistance < 1"), VoxelWorld->GetMaterialBlastResistance(1) < 1.0f);
	TestTrue(TEXT("Bedrock BlastResistance >= 100"), VoxelWorld->GetMaterialBlastResistance(4) >= 100.0f);
	TestTrue(TEXT("Grass bAllowRopeAttach == true"), VoxelWorld->GetMaterialRopeAttach(1));
	TestTrue(TEXT("Bedrock bAllowRopeAttach == false"), !VoxelWorld->GetMaterialRopeAttach(4));

	// Krater auf Grass: sollte abtragen.
	UWormVoxelChunkComponent* SurfaceChunk = VoxelWorld->GetChunkAtWorldPos(FVector(0, 0, 50));
	if (TestTrue(TEXT("Surface-Chunk gefunden"), SurfaceChunk != nullptr))
	{
		float DensityBefore;
		int32 MaterialIdBefore;
		SurfaceChunk->GetVoxelDensity(8, 8, 2, DensityBefore, MaterialIdBefore);

		VoxelWorld->ApplySphericalCrater(FVector(0, 0, 50), 100.0f, 1.0f, {});

		float DensityAfter;
		int32 MaterialIdAfter;
		SurfaceChunk->GetVoxelDensity(8, 8, 2, DensityAfter, MaterialIdAfter);

		TestTrue(TEXT("Krater trägt Grass ab (Dichte steigt Richtung 1)"), DensityAfter > DensityBefore);
	}

	// Krater auf Bedrock (Z < -300): sollte nicht abtragen.
	UWormVoxelChunkComponent* BedrockChunk = VoxelWorld->GetChunkAtWorldPos(FVector(0, 0, -400));
	if (TestTrue(TEXT("Bedrock-Chunk gefunden"), BedrockChunk != nullptr))
	{
		float DensityBefore;
		int32 MaterialIdBefore;
		BedrockChunk->GetVoxelDensity(8, 8, 0, DensityBefore, MaterialIdBefore);

		VoxelWorld->ApplySphericalCrater(FVector(0, 0, -400), 100.0f, 1.0f, {});

		float DensityAfter;
		int32 MaterialIdAfter;
		BedrockChunk->GetVoxelDensity(8, 8, 0, DensityAfter, MaterialIdAfter);

		TestEqual(TEXT("Krater trägt Bedrock nicht ab (Dichte unverändert)"), DensityAfter, DensityBefore);
	}

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVoxelRopeAttachmentTest,
	"Worms.Voxel.Materials.RopeAttachmentFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormVoxelRopeAttachmentTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Island generieren.
	WormsIsland::FWormIslandParams Params;
	Params.IslandRadius = 400.0f;
	Params.PeakHeight = 100.0f;

	VoxelWorld->InitializeWorld([&](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& Chunk)
	{
		Chunk.InitializeFromDensityFunction([&](const FVector& WorldPos)
		{
			return WormsIsland::EvalIslandDensity(WorldPos, Params);
		});
	});

	// Material-IDs: Grass/Dirt/Rock erlauben Rope, Bedrock nicht.
	TestTrue(TEXT("Grass erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(1));
	TestTrue(TEXT("Dirt erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(2));
	TestTrue(TEXT("Rock erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(3));
	TestFalse(TEXT("Bedrock erlaubt keine Rope"), VoxelWorld->GetMaterialRopeAttach(4));

	// Island-Schichtung prüfen: EvalIslandMaterialId sollte Grass oben, Bedrock unten liefern.
	const FVector SurfacePos(0, 0, 50);
	const int32 SurfaceMatId = WormsIsland::EvalIslandMaterialId(SurfacePos, Params);
	TestTrue(TEXT("Oberfläche hat MaterialId != 0 (solid)"), SurfaceMatId != 0);

	const FVector DeepPos(0, 0, -400);
	const int32 DeepMatId = WormsIsland::EvalIslandMaterialId(DeepPos, Params);
	TestEqual(TEXT("Tiefe Zone hat MaterialId == 4 (Bedrock)"), DeepMatId, 4);

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING