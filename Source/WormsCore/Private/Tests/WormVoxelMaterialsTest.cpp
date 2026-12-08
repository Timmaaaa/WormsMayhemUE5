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
	// Raster explizit setzen: Default ist 8x8x6 (zu gross fuer schnellen Test) und
	// die Chunk-Indizes haengen am Actor-Ursprung (WorldPosToChunkIndex), nicht an
	// CenterChunk=ZeroValue. 2x2x2 deckt -400..400 in jeder Achse (Chunk = 400 cm).
	VoxelWorld->ChunkGridDimensions = FIntVector(2, 2, 2);

	WormsIsland::FWormIslandParams Params;
	Params.IslandRadius = 400.0f;
	Params.PeakHeight = 100.0f;

	VoxelWorld->InitializeWorld([&](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& Chunk)
	{
		const TFunctionRef<int32(const FVector&)> MaterialFunc =
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandMaterialId(WorldPos, Params);
			};
		Chunk.InitializeFromDensityFunction(
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandDensity(WorldPos, Params);
			},
			&MaterialFunc);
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
	// Resistance-Lookup aus der Registry bauen (ApplyCrater erwartet explizite Map).
	TMap<int32, float> ResistanceLookup;
	for (int32 MatId = 1; MatId <= 4; ++MatId)
	{
		ResistanceLookup.Add(MatId, VoxelWorld->GetMaterialBlastResistance(MatId));
	}

	// --- Test 1: Krater traegt Grass ab ---
	// Sample-Positionen aus den tatsaechlich generierten Materialien waehlen.
	UWormVoxelChunkComponent* SurfaceChunk = VoxelWorld->GetChunkAtWorldPos(FVector(0, 0, 50));
	if (!TestTrue(TEXT("Surface-Chunk gefunden"), SurfaceChunk != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	int32 GrassLX = -1, GrassLY = -1, GrassLZ = -1;
	for (int32 Z = 0; Z < WormsVoxel::ChunkSize && GrassLX < 0; ++Z)
	{
		for (int32 Y = 0; Y < WormsVoxel::ChunkSize && GrassLX < 0; ++Y)
		{
			for (int32 X = 0; X < WormsVoxel::ChunkSize && GrassLX < 0; ++X)
			{
				float D;
				int32 M;
				if (SurfaceChunk->GetVoxelDensity(X, Y, Z, D, M) && M == 1 && D < 0.0f)
				{
					GrassLX = X; GrassLY = Y; GrassLZ = Z;
				}
			}
		}
	}
	TestTrue(TEXT("Grass-Voxel im Surface-Chunk vorhanden"), GrassLX >= 0);

	if (GrassLX >= 0)
	{
		float DensityBefore;
		int32 MaterialIdBefore;
		SurfaceChunk->GetVoxelDensity(GrassLX, GrassLY, GrassLZ, DensityBefore, MaterialIdBefore);

		// Krater exakt auf das Grass-Voxel zentrieren.
		const FVector CraterCenter = SurfaceChunk->LocalVoxelToWorld(GrassLX, GrassLY, GrassLZ);
		VoxelWorld->ApplySphericalCrater(CraterCenter, 150.0f, 1.0f, ResistanceLookup);

		float DensityAfter;
		int32 MaterialIdAfter;
		SurfaceChunk->GetVoxelDensity(GrassLX, GrassLY, GrassLZ, DensityAfter, MaterialIdAfter);

		TestTrue(TEXT("Krater traegt Grass ab (Dichte steigt Richtung 1)"), DensityAfter > DensityBefore);
	}

	// --- Test 2: Krater traegt Bedrock NICHT ab ---
	// Isolierter Chunk mit synthetischen Grass- und Bedrock-Voxeln.
	// (Die Insel bei PeakHeight=100 hat keine Bedrock-Voxeln in Reichweite —
	//  EvalIslandMaterialId liefert Bedrock nur bei Z<-300, aber dort ist
	//  EvalIslandDensity positiv (Luft). Darum direkter Chunk-Test.)
	UWormVoxelChunkComponent* BedrockChunk = NewObject<UWormVoxelChunkComponent>(VoxelWorld, TEXT("BedrockTestChunk"));
	BedrockChunk->ChunkIndex = FIntVector(99, 99, 99); // ausserhalb des Rasters
	BedrockChunk->RegisterComponent();
	BedrockChunk->AttachToComponent(VoxelWorld->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	BedrockChunk->SetRelativeLocation(FVector(9900.0f, 9900.0f, 0.0f)); // weit weg von anderen Chunks
	BedrockChunk->InitEmptyField();

	// Grass-Voxel bei (4,4,4): Dichte -5, Material 1
	BedrockChunk->SetVoxelDensity(4, 4, 4, -5.0f, 1);
	// Bedrock-Voxel bei (8,8,8): Dichte -10, Material 4
	BedrockChunk->SetVoxelDensity(8, 8, 8, -10.0f, 4);

	// Krater direkt auf das Bedrock-Voxel anwenden
	{
		float DensityBefore; int32 MatIdBefore;
		BedrockChunk->GetVoxelDensity(8, 8, 8, DensityBefore, MatIdBefore);

		const FVector CraterCenter = BedrockChunk->LocalVoxelToWorld(8, 8, 8);
		BedrockChunk->ApplyCrater(CraterCenter, 150.0f, 1.0f, ResistanceLookup);

		float DensityAfter; int32 MatIdAfter;
		BedrockChunk->GetVoxelDensity(8, 8, 8, DensityAfter, MatIdAfter);

		TestTrue(TEXT("Bedrock-Dichte vor Krater negativ"), DensityBefore < 0.0f);
		TestEqual(TEXT("Krater traegt Bedrock NICHT ab"), DensityAfter, DensityBefore);
	}

	// Kontroll-Test: Grass-Voxel im selben Chunk WIRD abgetragen
	{
		float DensityBefore; int32 MatIdBefore;
		BedrockChunk->GetVoxelDensity(4, 4, 4, DensityBefore, MatIdBefore);

		const FVector CraterCenter = BedrockChunk->LocalVoxelToWorld(4, 4, 4);
		BedrockChunk->ApplyCrater(CraterCenter, 150.0f, 1.0f, ResistanceLookup);

		float DensityAfter; int32 MatIdAfter;
		BedrockChunk->GetVoxelDensity(4, 4, 4, DensityAfter, MatIdAfter);

		TestTrue(TEXT("Krater traegt Grass-Voxel ab"), DensityAfter > DensityBefore);
	}

	// Cleanup
	BedrockChunk->DestroyComponent();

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
		const TFunctionRef<int32(const FVector&)> MaterialFunc =
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandMaterialId(WorldPos, Params);
			};
		Chunk.InitializeFromDensityFunction(
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandDensity(WorldPos, Params);
			},
			&MaterialFunc);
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