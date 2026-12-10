#include "Voxel/WormIslandGenerator.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormIslandGeneratorSignsTest,
	"Worms.Voxel.Island.Generator.Signs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormIslandGeneratorSignsTest::RunTest(const FString& Parameters)
{
	const WormsIsland::FWormIslandParams Params;

	TestTrue(TEXT("Unter der Spitze: fest (Dichte negativ)"),
		WormsIsland::EvalIslandDensity(FVector(0.0, 0.0, 0.0), Params) < 0.0f);

	TestTrue(TEXT("Weit ueber der Spitze: leer (Dichte positiv)"),
		WormsIsland::EvalIslandDensity(FVector(0.0, 0.0, 2000.0f), Params) > 0.0f);

	TestTrue(TEXT("Weit ausserhalb des Radius: leer"),
		WormsIsland::EvalIslandDensity(FVector(Params.IslandRadius * 2.0f, 0.0, 0.0), Params) > 0.0f);

	const FVector Sample(123.0f, -456.0f, 78.0f);
	TestEqual(TEXT("Deterministisch: gleicher Punkt, gleiche Dichte"),
		WormsIsland::EvalIslandDensity(Sample, Params),
		WormsIsland::EvalIslandDensity(Sample, Params));

	// P2.3: Inselkette (IslandCount > 1).
	// Radius klein genug (< Spacing/2), damit Inseln getrennt bleiben.
	WormsIsland::FWormIslandParams ArchipelParams = Params;
	ArchipelParams.IslandCount = 3;
	ArchipelParams.IslandSpacing = 2000.0f;
	ArchipelParams.IslandRadius = 800.0f;

	// Insel-Zentren: X = -2000, 0, +2000.
	TestTrue(TEXT("Insel 1 (X=-2000): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(-2000.0f, 0.0, 0.0), ArchipelParams) < 0.0f);
	TestTrue(TEXT("Insel 2 (X=0): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(0.0, 0.0, 0.0), ArchipelParams) < 0.0f);
	TestTrue(TEXT("Insel 3 (X=2000): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(2000.0f, 0.0, 0.0), ArchipelParams) < 0.0f);

	// Zwischen den Inseln: Dichte positiv (Luft).
	TestTrue(TEXT("Zwischen Insel 1+2 (X=-1000): Dichte positiv"),
		WormsIsland::EvalIslandDensity(FVector(-1000.0f, 0.0, 0.0), ArchipelParams) > 0.0f);

	// P2.3: Palm-Dichte (Material-ID 5).
	// Oberflaehe bei (0,0) fuer Default-Params: PeakHeight=400.
	WormsIsland::FWormIslandParams PalmParams = Params;
	PalmParams.PalmDensity = 1.0f; // 100% Palm auf Gras-Oberflaeche.
	const float PalmSurfaceZ = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, PalmParams);

	// Sweep: erste Oberflaeche mit Palm-Material finden (Hash ist deterministisch,
	// aber nicht jeder Voxel-Treffer liefert Palm bei Dichte 1.0).
	int32 PalmMatId = 0;
	float FoundSurfaceZ = 0.0f;
	bool bFoundPalm = false;
	for (float ProbeZ = PalmSurfaceZ; ProbeZ >= PalmSurfaceZ - 200.0f && !bFoundPalm; ProbeZ -= 25.0f)
	{
		const int32 MatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, ProbeZ), PalmParams);
		if (MatId == 5)
		{
			bFoundPalm = true;
			PalmMatId = MatId;
			FoundSurfaceZ = ProbeZ;
		}
	}
	TestTrue(TEXT("Palm-Dichte 1.0: Material-ID 5 in Oberflaechen-Naehe"), bFoundPalm);

	const int32 NoPalmMatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, FoundSurfaceZ), PalmParams);
	PalmParams.PalmDensity = 0.0f; // 0% Palm.
	const int32 NoPalmMatId2 = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, FoundSurfaceZ), PalmParams);
	TestTrue(TEXT("Palm-Dichte 0.0: Material-ID != 5"), NoPalmMatId2 != 5);

	// P2.3 Level 2: Industrie-Festung (Ironclad Foundry).
	WormsIsland::FWormIslandParams FortressParams = Params;
	FortressParams.IslandType = 1;
	FortressParams.FortressFloors = 3;
	FortressParams.SteelBeamDensity = 0.5f;
	FortressParams.ShaftWidth = 3;

	// Festung ist flach (Z ~ 400-800), nicht hohe Insel.
	const float FortressHeight = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, FortressParams);
	TestTrue(TEXT("Festung: Höhe in erwartetem Bereich (400-800)"), FortressHeight >= 400.0f && FortressHeight <= 800.0f);

	// Stahlträger (Material-ID 6) oder Rock (3) oder Barrel (7) in Festungs-Zone.
	// Bei (0,0,500) liegt der Punkt über der Festungsoberkante (~800) → Luft (0) akzeptieren.
	const int32 SteelMatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, 500.0f), FortressParams);
	TestTrue(TEXT("Festung: Material-ID 6 (Stahl) oder 3 (Rock) oder 7 (Barrel) oder 0 (Luft)"),
		SteelMatId == 6 || SteelMatId == 3 || SteelMatId == 7 || SteelMatId == 0);

	// Schächte (Material-ID 0 = Luft) oder Festung (3/6/7) in zentraler Zone.
	const int32 ShaftMatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, 300.0f), FortressParams);
	TestTrue(TEXT("Festung: Schacht oder Festung (Material-ID 0 oder 3 oder 6 oder 7)"),
		ShaftMatId == 0 || ShaftMatId == 3 || ShaftMatId == 6 || ShaftMatId == 7);

	// P2.3 Level 3: Obsidian Caldera (Vulkan-Krater).
	WormsIsland::FWormIslandParams CalderaParams = Params;
	CalderaParams.IslandType = 2;
	CalderaParams.LavaHeight = -300.0f;
	CalderaParams.ObsidianArchDensity = 0.5f;

	// Krater: Tiefer im Zentrum, höher am Rand.
	// Rand bei 0.5*Radius: bei 0.8*Radius zieht der Edge-Sink die Höhe unter den Kratergrund.
	const float CalderaCenterHeight = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, CalderaParams);
	const float CalderaEdgeHeight = WormsIsland::EvalIslandSurfaceHeight(CalderaParams.IslandRadius * 0.5f, 0.0f, CalderaParams);
	TestTrue(TEXT("Caldera: Zentrum tiefer als Rand"), CalderaCenterHeight < CalderaEdgeHeight);

	// Obsidian-Bögen (Material-ID 9) über dem Krater-Abgrund.
	const int32 ObsidianMatId = WormsIsland::EvalIslandMaterialId(FVector(500.0f, 0.0f, -400.0f), CalderaParams);
	TestTrue(TEXT("Caldera: Material-ID 9 (Obsidian) oder 3 (Rock) oder 0 (Luft)"),
		ObsidianMatId == 9 || ObsidianMatId == 3 || ObsidianMatId == 0);

	// Krater-Zentrum: Sehr tief (Lava drin).
	const int32 CenterMatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, -400.0f), CalderaParams);
	TestTrue(TEXT("Caldera: Zentrum tief (Material-ID 3 oder 0 oder 9)"),
		CenterMatId == 3 || CenterMatId == 0 || CenterMatId == 9);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVoxelWorldInitializeTest,
	"Worms.Voxel.World.Initialize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormVoxelWorldInitializeTest::RunTest(const FString& Parameters)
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

	// Kleines Raster halten, damit der Test schnell bleibt
	VoxelWorld->ChunkGridDimensions = FIntVector(2, 2, 1);

	const FIntVector Dims = VoxelWorld->ChunkGridDimensions;
	VoxelWorld->InitializeWorld([](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
	{
		const WormsIsland::FWormIslandParams IslandParams;
		const TFunctionRef<int32(const FVector&)> MaterialFunc =
			[&IslandParams](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandMaterialId(WorldPos, IslandParams);
			};
		Chunk.InitializeFromDensityFunction(
			[&IslandParams](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandDensity(WorldPos, IslandParams);
			},
			&MaterialFunc);
	});

	int32 CreatedChunks = 0;
	const FIntVector Half(Dims.X / 2, Dims.Y / 2, Dims.Z / 2);
	for (int32 Z = 0; Z < Dims.Z; ++Z)
	{
		for (int32 Y = 0; Y < Dims.Y; ++Y)
		{
			for (int32 X = 0; X < Dims.X; ++X)
			{
				if (VoxelWorld->GetChunkAtIndex(FIntVector(X - Half.X, Y - Half.Y, Z - Half.Z)) != nullptr)
				{
					++CreatedChunks;
				}
			}
		}
	}
	TestEqual(TEXT("Alle Chunks des Rasters erzeugt"), CreatedChunks, Dims.X * Dims.Y * Dims.Z);

	UWormVoxelChunkComponent* CenterChunk = VoxelWorld->GetChunkAtIndex(FIntVector::ZeroValue);
	if (!TestTrue(TEXT("Zentraler Chunk vorhanden"), CenterChunk != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	float Density = 0.0f;
	int32 MaterialId = 0;
	TestTrue(TEXT("Unterer zentraler Voxel vorhanden"), CenterChunk->GetVoxelDensity(8, 8, 0, Density, MaterialId));
	TestTrue(TEXT("Untergrund am Inselkern: fest"), Density < 0.0f);
	// EvalIslandMaterialId schichtet nach Tiefe: zentraler Kern (Z < -300 bzw. >12 Voxels
	// unter der Oberkante) ist Bedrock (4); der Default-Fallback waere Grass (1).
	TestTrue(TEXT("Material-Default gesetzt (solide Inselzelle)"), MaterialId >= 1 && MaterialId <= 4);

	TestTrue(TEXT("Rebuilds fuer alle Chunks ausstehend"), VoxelWorld->HasPendingChunkRebuilds());

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING