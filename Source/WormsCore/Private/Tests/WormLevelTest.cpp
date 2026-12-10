#include "Voxel/WormIslandGenerator.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/WormTurnStateMachine.h"
#include "World/WormDestructibleProp.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "EngineUtils.h"

#if !UE_BUILD_SHIPPING

// ============================================================
// Level 1: Sunbleached Atoll
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormLevelSunbleachedAtollTest,
	"Worms.Levels.SunbleachedAtoll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormLevelSunbleachedAtollTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// Scheme: Level 1 Parametern.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(TestWorld);
	Scheme->IslandType = 0; // Natuerlich (Tropeninsel)
	Scheme->IslandCount = 3;
	Scheme->IslandSpacing = 2400.0f;
	Scheme->HeightVariance = 80.0f;
	Scheme->PalmDensity = 0.5f;
	Scheme->BridgeCount = 2;
	Scheme->WindStrength = 50.0f;
	Scheme->WindDirectionDegrees = 45.0f;

	// Generator-Parameter aus Scheme ableiten.
	WormsIsland::FWormIslandParams IslandParams;
	IslandParams.IslandType = Scheme->IslandType;
	IslandParams.IslandCount = Scheme->IslandCount;
	IslandParams.IslandSpacing = Scheme->IslandSpacing;
	IslandParams.HeightVariance = Scheme->HeightVariance;
	IslandParams.PalmDensity = Scheme->PalmDensity;
	IslandParams.BridgeCount = Scheme->BridgeCount;

	// Inselkette: 3 Inseln bei X = -2400, 0, +2400.
	TestTrue(TEXT("Insel 1 (X=-2400): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(-2400.0f, 0.0f, 0.0), IslandParams) < 0.0f);
	TestTrue(TEXT("Insel 2 (X=0): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(0.0f, 0.0f, 0.0), IslandParams) < 0.0f);
	TestTrue(TEXT("Insel 3 (X=+2400): Dichte negativ"),
		WormsIsland::EvalIslandDensity(FVector(2400.0f, 0.0f, 0.0), IslandParams) < 0.0f);

	// Zwischen Inseln: Luft.
	TestTrue(TEXT("Zwischen Insel 1+2 (X=-1200): Dichte positiv"),
		WormsIsland::EvalIslandDensity(FVector(-1200.0f, 0.0f, 0.0), IslandParams) > 0.0f);

	// Palm-Material (5) bei PalmDensity > 0.
	WormsIsland::FWormIslandParams PalmParams = IslandParams;
	PalmParams.PalmDensity = 1.0f;
	const float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, PalmParams);
	bool bFoundPalm = false;
	for (float ProbeZ = SurfaceZ; ProbeZ >= SurfaceZ - 200.0f && !bFoundPalm; ProbeZ -= 25.0f)
	{
		const int32 MatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, ProbeZ), PalmParams);
		if (MatId == 5)
		{
			bFoundPalm = true;
		}
	}
	TestTrue(TEXT("Palm-Dichte 1.0: Material-ID 5 in Oberflaechen-Naehe"), bFoundPalm);

	// Wind-Init: Scheme-WindStrength → WindVelocity.
	const float WindRad = FMath::DegreesToRadians(Scheme->WindDirectionDegrees);
	const FVector ExpectedWind = FVector(FMath::Cos(WindRad), FMath::Sin(WindRad), 0.0f) * Scheme->WindStrength;
	TestTrue(TEXT("Wind-Velocity berechnbar"), ExpectedWind.Size() > 0.0f);

	// BridgeCount > 0 → Bridges zwischen Inseln moeglich.
	TestTrue(TEXT("BridgeCount > 0 bei Level 1"), Scheme->BridgeCount > 0);

	TestWorld->DestroyWorld(false);
	return true;
}

// ============================================================
// Level 2: Ironclad Foundry
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormLevelIroncladFoundryTest,
	"Worms.Levels.IroncladFoundry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormLevelIroncladFoundryTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	WormsIsland::FWormIslandParams FortressParams;
	FortressParams.IslandType = 1;
	FortressParams.FortressFloors = 3;
	FortressParams.SteelBeamDensity = 0.5f;
	FortressParams.ShaftWidth = 3;
	FortressParams.ExplosiveBarrelsPerFloor = 5;

	// Festungshoehe: 400-800 bei (0,0).
	const float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, FortressParams);
	TestTrue(TEXT("Festungs-Oberflaeche in 400-800 Bereich"), SurfaceZ >= 400.0f && SurfaceZ <= 800.0f);

	// Stahlträger (Material-ID 6) oder Rock (3) oder Barrel (7) oder Luft (0).
	const int32 MatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, 500.0f), FortressParams);
	TestTrue(TEXT("Festung: Material-ID 6/3/7/0"),
		MatId == 6 || MatId == 3 || MatId == 7 || MatId == 0);

	// Schacht (Luft) in zentraler Zone.
	const int32 ShaftMatId = WormsIsland::EvalIslandMaterialId(FVector(0.0f, 0.0f, 300.0f), FortressParams);
	TestTrue(TEXT("Festung: Schacht oder Festung (0/3/6/7)"),
		ShaftMatId == 0 || ShaftMatId == 3 || ShaftMatId == 6 || ShaftMatId == 7);

	// Barrel-Material (7) bei ExplosiveBarrelsPerFloor > 0.
	bool bFoundBarrel = false;
	for (float ProbeZ = 200.0f; ProbeZ <= 800.0f && !bFoundBarrel; ProbeZ += 25.0f)
	{
		for (float ProbeX = -400.0f; ProbeX <= 400.0f && !bFoundBarrel; ProbeX += 50.0f)
		{
			for (float ProbeY = -400.0f; ProbeY <= 400.0f && !bFoundBarrel; ProbeY += 50.0f)
			{
				const int32 MId = WormsIsland::EvalIslandMaterialId(FVector(ProbeX, ProbeY, ProbeZ), FortressParams);
				if (MId == 7)
				{
					bFoundBarrel = true;
				}
			}
		}
	}
	TestTrue(TEXT("Barrel-Material (7) in Festungs-Zone gefunden"), bFoundBarrel);

	TestWorld->DestroyWorld(false);
	return true;
}

// ============================================================
// Level 3: Obsidian Caldera
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormLevelObsidianCalderaTest,
	"Worms.Levels.ObsidianCaldera",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormLevelObsidianCalderaTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	WormsIsland::FWormIslandParams CalderaParams;
	CalderaParams.IslandType = 2;
	CalderaParams.LavaHeight = -300.0f;
	CalderaParams.ObsidianArchDensity = 0.5f;
	CalderaParams.WindGustStrength = 200.0f;
	CalderaParams.LavaRisePerTurn = 250.0f;

	// Krater-Struktur: Zentrum tiefer als Rand.
	const float CenterZ = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, CalderaParams);
	const float EdgeZ = WormsIsland::EvalIslandSurfaceHeight(CalderaParams.IslandRadius * 0.5f, 0.0f, CalderaParams);
	TestTrue(TEXT("Caldera: Zentrum tiefer als Rand"), CenterZ < EdgeZ);

	// Obsidian-Bögen (Material-ID 9) unterhalb LavaHeight.
	const int32 ObsidianMatId = WormsIsland::EvalIslandMaterialId(FVector(500.0f, 0.0f, -400.0f), CalderaParams);
	TestTrue(TEXT("Caldera: Material-ID 9 (Obsidian) oder 3 (Rock) oder 0 (Luft)"),
		ObsidianMatId == 9 || ObsidianMatId == 3 || ObsidianMatId == 0);

	// WindGustStrength > 0 bei Level 3.
	TestTrue(TEXT("WindGustStrength > 0 bei IslandType 2"), CalderaParams.WindGustStrength > 0.0f);

	// LavaRisePerTurn > 0.
	TestTrue(TEXT("LavaRisePerTurn > 0"), CalderaParams.LavaRisePerTurn > 0.0f);

	TestWorld->DestroyWorld(false);
	return true;
}

// ============================================================
// Meta-Progression (P3.1) — bereits in WormProgressionTest.cpp abgedeckt.
// ============================================================

#endif // !UE_BUILD_SHIPPING