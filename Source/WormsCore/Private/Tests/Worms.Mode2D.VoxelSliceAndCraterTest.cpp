#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Voxel/WormIslandGenerator.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorms2DVoxelSliceAndCraterTest,
	"Worms.Mode2D.VoxelSliceAndCrater",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorms2DVoxelSliceAndCraterTest::RunTest(const FString& Parameters)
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

	// --- 2D-Querschnitts-Insel: schmales Y-Band ---
	const float PlaneY = 0.0f;
	const float YHalfWidth = 200.0f;

	// Capture by VALUE, not by reference, to avoid dangling reference crashes
	// in the TFunctionRef when the inner lambda goes out of scope.
	const WormsIsland::FWormIslandParams IslandParams; // Value capture

	VoxelWorld->ChunkGridDimensions = FIntVector(4, 4, 3);
	VoxelWorld->InitializeWorld(
		[IslandParams, PlaneY, YHalfWidth](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
		{
			// MaterialFunc captures IslandParams by VALUE (safe).
			const TFunctionRef<int32(const FVector&)> MaterialFunc =
				[IslandParams](const FVector& WorldPos)
				{
					return WormsIsland::EvalIslandMaterialId(WorldPos, IslandParams);
				};

			// Density lambda captures IslandParams by VALUE (safe).
			Chunk.InitializeFromDensityFunction(
				[IslandParams, PlaneY, YHalfWidth](const FVector& WorldPos) -> float
				{
					const float BaseDensity = WormsIsland::EvalIslandDensity(WorldPos, IslandParams);
					if (FMath::Abs(WorldPos.Y - PlaneY) > YHalfWidth)
					{
						return 2.0f; // Ausserhalb des 2D-Bandes: Luft
					}
					return BaseDensity;
				},
				&MaterialFunc);
		});

	// --- Pruefe: Chunks ausserhalb des Y-Bandes sind leer ---
	// Chunk-Index (-2, 1, -1) liegt weit ausserhalb (Y > 200)
	UWormVoxelChunkComponent* FarChunk = VoxelWorld->GetChunkAtIndex(FIntVector(-2, 1, -1));
	if (TestTrue(TEXT("Farbchunk (Y weit weg) vorhanden"), FarChunk != nullptr))
	{
		const FVector FarOrigin = FarChunk->GetChunkOrigin();
		const FVector SamplePos = FarOrigin + FVector(WormsVoxel::VoxelSize * 8.0f,
			WormsVoxel::VoxelSize * 8.0f, WormsVoxel::VoxelSize * 8.0f);

		float Density = 0.0f;
		int32 MatId = 0;
		int32 LX = 0, LY = 0, LZ = 0;
		if (FarChunk->WorldToLocalVoxel(SamplePos, LX, LY, LZ))
		{
			FarChunk->GetVoxelDensity(LX, LY, LZ, Density, MatId);
			TestTrue(TEXT("Voxel ausserhalb 2D-Bands: leer (Dichte > 0)"), Density > 0.0f);
		}
	}

	// --- Pruefe: Chunk (0,1,1) hat festen Voxel am Inselkern ---
	// Chunk (0,1,1) Origin = (-800, -400, 0). Sample (8,8,8) = (-600, -200, 200).
	// Island surface at (-600,-200): radial=0.32 -> Height~364. Density = (200-364)/25 < 0 (fest).
	// Use GetChunkAtWorldPos to find the chunk containing the island center.
	UWormVoxelChunkComponent* NearChunk = VoxelWorld->GetChunkAtWorldPos(FVector(0.0, 0.0, 0.0));
	if (TestTrue(TEXT("Nahechunk (am Inselkern) vorhanden"), NearChunk != nullptr))
	{
		// Use WorldToLocalVoxel to find the correct local coords for world (0,0,0).
		int32 LX = 0, LY = 0, LZ = 0;
		if (NearChunk->WorldToLocalVoxel(FVector(0.0, 0.0, 0.0), LX, LY, LZ))
		{
			float Density = 0.0f;
			int32 MaterialId = 0;
			TestTrue(TEXT("Unterer zentraler Voxel vorhanden"), NearChunk->GetVoxelDensity(LX, LY, LZ, Density, MaterialId));
			// Zentraler Bereich der Insel sollte fest sein (Dichte < 0).
			TestTrue(TEXT("Voxel innerhalb 2D-Bands am Kern: fest (Dichte < 0)"), Density < 0.0f);
		}
	}

	// --- Krater durch 2D-Band ---
	const FVector CraterCenter(0.0f, PlaneY, 100.0f);
	const float CraterRadius = 150.0f;
	TMap<int32, float> ResistanceLookup;
	VoxelWorld->ApplySphericalCrater(CraterCenter, CraterRadius, 1.0f, ResistanceLookup);

	// Pruefe ob Kraterzentrum leer ist
	UWormVoxelChunkComponent* CraterChunk = VoxelWorld->GetChunkAtWorldPos(CraterCenter);
	if (TestTrue(TEXT("Chunk am Kraterzentrum vorhanden"), CraterChunk != nullptr))
	{
		int32 LX = 0, LY = 0, LZ = 0;
		if (CraterChunk->WorldToLocalVoxel(CraterCenter, LX, LY, LZ))
		{
			float Density = 0.0f;
			int32 MatId = 0;
			CraterChunk->GetVoxelDensity(LX, LY, LZ, Density, MatId);
			TestTrue(TEXT("Kraterzentrum nach ApplySphericalCrater: leer (Dichte > 0)"), Density > 0.0f);
		}
	}

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING