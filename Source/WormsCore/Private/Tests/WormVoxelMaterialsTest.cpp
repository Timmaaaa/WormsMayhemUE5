#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormVoxelMaterialAsset.h"
#include "Voxel/WormIslandGenerator.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVoxelBlastResistanceTest,
	"Worms.Voxel.Materials.BlastResistance",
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

	UWormVoxelMaterialAsset* RockMat = NewObject<UWormVoxelMaterialAsset>(GetTransientPackage());
	RockMat->MaterialId = 3;
	RockMat->BlastResistance = 0.8f;
	RockMat->bAllowRopeAttach = true;
	VoxelWorld->RegisterVoxelMaterial(RockMat);

	// Builtin-Defaults prüfen (kein Bedrock).
	TestTrue(TEXT("Grass BlastResistance < 1"), VoxelWorld->GetMaterialBlastResistance(1) < 1.0f);
	TestTrue(TEXT("Rock BlastResistance < 1"), VoxelWorld->GetMaterialBlastResistance(3) < 1.0f);
	TestTrue(TEXT("Grass bAllowRopeAttach == true"), VoxelWorld->GetMaterialRopeAttach(1));
	TestTrue(TEXT("Rock bAllowRopeAttach == true"), VoxelWorld->GetMaterialRopeAttach(3));

	// Krater auf Grass & Rock: beide sollten abtragen.
	// Resistance-Lookup aus der Registry bauen (ApplyCrater erwartet explizite Map).
	TMap<int32, float> ResistanceLookup;
	for (int32 MatId = 1; MatId <= 3; ++MatId)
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

	// --- Test 2: Krater traegt sowohl Grass als auch Rock ab (100% zerstoerbar, kein Bedrock) ---
	UWormVoxelChunkComponent* DestructChunk = NewObject<UWormVoxelChunkComponent>(VoxelWorld, TEXT("DestructTestChunk"));
	DestructChunk->ChunkIndex = FIntVector(99, 99, 99); // ausserhalb des Rasters
	DestructChunk->RegisterComponent();
	DestructChunk->AttachToComponent(VoxelWorld->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	DestructChunk->SetRelativeLocation(FVector(9900.0f, 9900.0f, 0.0f)); // weit weg von anderen Chunks
	DestructChunk->InitEmptyField();

	// Grass-Voxel bei (4,4,4): Dichte -5, Material 1
	DestructChunk->SetVoxelDensity(4, 4, 4, -5.0f, 1);
	// Rock-Voxel bei (8,8,8): Dichte -1.0, Material 3
	DestructChunk->SetVoxelDensity(8, 8, 8, -1.0f, 3);

	// Krater direkt auf das Rock-Voxel anwenden
	{
		float DensityBefore; int32 MatIdBefore;
		DestructChunk->GetVoxelDensity(8, 8, 8, DensityBefore, MatIdBefore);

		const FVector CraterCenter = DestructChunk->LocalVoxelToWorld(8, 8, 8);
		DestructChunk->ApplyCrater(CraterCenter, 150.0f, 1.0f, ResistanceLookup);

		float DensityAfter; int32 MatIdAfter;
		DestructChunk->GetVoxelDensity(8, 8, 8, DensityAfter, MatIdAfter);

		TestTrue(TEXT("Rock-Dichte vor Krater negativ"), DensityBefore < 0.0f);
		TestTrue(TEXT("Krater traegt Rock ab"), DensityAfter > DensityBefore);
	}

	// Kontroll-Test: Grass-Voxel im selben Chunk WIRD abgetragen
	{
		float DensityBefore; int32 MatIdBefore;
		DestructChunk->GetVoxelDensity(4, 4, 4, DensityBefore, MatIdBefore);

		const FVector CraterCenter = DestructChunk->LocalVoxelToWorld(4, 4, 4);
		DestructChunk->ApplyCrater(CraterCenter, 150.0f, 1.0f, ResistanceLookup);

		float DensityAfter; int32 MatIdAfter;
		DestructChunk->GetVoxelDensity(4, 4, 4, DensityAfter, MatIdAfter);

		TestTrue(TEXT("Krater traegt Grass-Voxel ab"), DensityAfter > DensityBefore);
	}

	// Cleanup
	DestructChunk->DestroyComponent();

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

	// Material-IDs: Grass/Dirt/Rock erlauben Rope, Steel/Obsidian nicht (kein Bedrock).
	TestTrue(TEXT("Grass erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(1));
	TestTrue(TEXT("Dirt erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(2));
	TestTrue(TEXT("Rock erlaubt Rope"), VoxelWorld->GetMaterialRopeAttach(3));
	TestFalse(TEXT("Steel erlaubt keine Rope"), VoxelWorld->GetMaterialRopeAttach(6));

	// Island-Schichtung prüfen: EvalIslandMaterialId sollte Grass oben, Rock unten liefern (kein Bedrock).
	const FVector SurfacePos(0, 0, 50);
	const int32 SurfaceMatId = WormsIsland::EvalIslandMaterialId(SurfacePos, Params);
	TestTrue(TEXT("Oberfläche hat MaterialId != 0 (solid)"), SurfaceMatId != 0);

	const FVector DeepPos(0, 0, -400);
	const int32 DeepMatId = WormsIsland::EvalIslandMaterialId(DeepPos, Params);
	TestEqual(TEXT("Tiefe Zone hat MaterialId == 3 (Rock, kein Bedrock)"), DeepMatId, 3);

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormVoxelFullDestructibilityNoBedrockTest,
	"Worms.Voxel.FullDestructibilityNoBedrock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormVoxelFullDestructibilityNoBedrockTest::RunTest(const FString& Parameters)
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

	VoxelWorld->ChunkGridDimensions = FIntVector(2, 2, 2);

	WormsIsland::FWormIslandParams Params;
	Params.IslandRadius = 400.0f;
	Params.PeakHeight = 150.0f;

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

	// 1. Kein einziges Voxel darf MaterialId == 4 (Bedrock) besitzen.
	int32 BedrockCount = 0;
	for (int32 CX = -1; CX <= 0; ++CX)
	{
		for (int32 CY = -1; CY <= 0; ++CY)
		{
			for (int32 CZ = -1; CZ <= 0; ++CZ)
			{
				UWormVoxelChunkComponent* Chunk = VoxelWorld->GetChunkAtIndex(FIntVector(CX, CY, CZ));
				if (!Chunk)
				{
					continue;
				}
				for (int32 MatId : Chunk->GetMaterialIdField())
				{
					if (MatId == 4)
					{
						++BedrockCount;
					}
				}
			}
		}
	}
	TestEqual(TEXT("Kein Bedrock-Material (ID 4) in der gesamten Insel"), BedrockCount, 0);

	// 2. Krater am Boden und an der Seite stanzen ein komplettes Loch durch die Insel.
	TMap<int32, float> ResistanceLookup;
	for (int32 MatId = 1; MatId <= 9; ++MatId)
	{
		ResistanceLookup.Add(MatId, VoxelWorld->GetMaterialBlastResistance(MatId));
	}

	// Unterer Chunk (0, 0, -1) bei (X=12.5, Y=12.5, Z=-387.5 .. -12.5):
	// Mehrfache starke Krater bohren von unten bis oben durch.
	for (int32 ZStep = -400; ZStep <= 200; ZStep += 100)
	{
		VoxelWorld->ApplySphericalCrater(FVector(12.5f, 12.5f, static_cast<float>(ZStep)), 250.0f, 1.0f, ResistanceLookup);
	}
	// Seitenkrater bei X=200
	VoxelWorld->ApplySphericalCrater(FVector(200.0f, 12.5f, 0.0f), 250.0f, 1.0f, ResistanceLookup);

	UWormVoxelChunkComponent* BottomChunk = VoxelWorld->GetChunkAtIndex(FIntVector(0, 0, -1));
	if (TestTrue(TEXT("BottomChunk (0,0,-1) existiert"), BottomChunk != nullptr))
	{
		float BottomDensity = -1.0f;
		int32 BottomMat = 0;
		BottomChunk->GetVoxelDensity(0, 0, 0, BottomDensity, BottomMat);
		TestTrue(TEXT("Boden-Voxel komplett zu Luft gesprengt (kein unzerstoerbarer Boden)"), BottomDensity > WormsVoxel::DensitySolidThreshold);
	}

	UWormVoxelChunkComponent* SideChunk = VoxelWorld->GetChunkAtIndex(FIntVector(0, 0, 0));
	if (TestTrue(TEXT("SideChunk (0,0,0) existiert"), SideChunk != nullptr))
	{
		float SideDensity = -1.0f;
		int32 SideMat = 0;
		SideChunk->GetVoxelDensity(8, 0, 0, SideDensity, SideMat);
		TestTrue(TEXT("Seiten-Voxel komplett zu Luft gesprengt"), SideDensity > WormsVoxel::DensitySolidThreshold);
	}

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING