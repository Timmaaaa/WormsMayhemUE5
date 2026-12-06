#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Movement/WormCharacter.h"
#include "Movement/WormRopeComponent.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Components/BoxComponent.h"
#include "Interfaces/Interface_CollisionDataProvider.h"
#include "DynamicMesh/DynamicMesh3.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormRopeWrapOnCraterTest,
	"Worms.Movement.Rope.WrapOnCrater",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormRopeWrapOnCraterTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AddWarning(FString::Printf(TEXT("DIAG physicsScene nach CreateWorld = %s"),
		TestWorld->GetPhysicsScene() ? TEXT("ja") : TEXT("nein")));

	if (TestWorld->GetPhysicsScene() == nullptr)
	{
		TestWorld->CreatePhysicsScene();
		AddWarning(FString::Printf(TEXT("DIAG physicsScene nach CreatePhysicsScene = %s"),
			TestWorld->GetPhysicsScene() ? TEXT("ja") : TEXT("nein")));
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("Voxel-Welt gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Raster 2x2x2 deckt -400..400 in jeder Achse (Chunk = 400 cm)
	VoxelWorld->ChunkGridDimensions = FIntVector(2, 2, 2);

	// Platte mit Oberkante bei Z=100; darunter fest. Der Dichte-Gradient laeuft
	// ueber 200 cm pro Density-Einheit, damit der Krater (Strength <= 1.0)
	// eine messbare Schale von ~90 cm Tiefe hinterlaesst.
	VoxelWorld->InitializeWorld([](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
	{
		Chunk.InitializeFromDensityFunction([](const FVector& WorldPos)
		{
			return (WorldPos.Z - 100.0f) / 200.0f;
		});
	});

	// Krater-Schale in der Plattformmitte aushoehlen
	const FVector CraterCenter(0.0f, 0.0f, 100.0f);
	VoxelWorld->ApplySphericalCrater(CraterCenter, 200.0f, 1.0f, TMap<int32, float>());

	// Kollisionsnetze synchron aufbauen. Physics-State sofort neu erzeugen:
	// normale Updates sind end-of-frame deferred und laufen in einer
	// nicht-getickten Testwelt nie an.
	int32 TotalTriangles = 0;
	for (int32 Z = -1; Z <= 0; ++Z)
	{
		for (int32 Y = -1; Y <= 0; ++Y)
		{
			for (int32 X = -1; X <= 0; ++X)
			{
				if (UWormVoxelChunkComponent* Chunk = VoxelWorld->GetChunkAtIndex(FIntVector(X, Y, Z)))
				{
					Chunk->RebuildMeshSync();
					if (Chunk->GetDynamicMesh() && Chunk->GetDynamicMesh()->GetMeshPtr())
					{
						TotalTriangles += Chunk->GetDynamicMesh()->GetMeshPtr()->TriangleCount();
					}
					const bool bBefore = Chunk->IsPhysicsStateCreated();
					Chunk->RecreatePhysicsState();
					AddWarning(FString::Printf(TEXT("DIAG chunk(%d,%d,%d) physicsState vor=%d nach=%d"),
						X, Y, Z, bBefore ? 1 : 0, Chunk->IsPhysicsStateCreated() ? 1 : 0));
				}
			}
		}
	}
	AddWarning(FString::Printf(TEXT("DIAG triangles=%d"), TotalTriangles));

	// Trimesh-Kollisionsdaten des Probe-Chunks pruefen
	UWormVoxelChunkComponent* ProbeChunk = VoxelWorld->GetChunkAtIndex(FIntVector(0, 0, 0));
	if (ProbeChunk)
	{
		FTriMeshCollisionData TriData;
		const bool bGotTri = ProbeChunk->GetPhysicsTriMeshData(&TriData, true);
		AddWarning(FString::Printf(TEXT("DIAG trimesh got=%d verts=%d indices=%d response=%d"),
			bGotTri ? 1 : 0, TriData.Vertices.Num(), TriData.Indices.Num(),
			static_cast<int32>(ProbeChunk->GetCollisionResponseToChannel(ECC_Visibility))));
	}

	// Kontrolle: einfache Box-Kollision (eigener Trace-Pfad, x=500 ausserhalb
	// des Voxel-Rasters) muss in der Test-Welt tracebar sein
	UBoxComponent* ControlBox = NewObject<UBoxComponent>(VoxelWorld, TEXT("ControlBox"));
	ControlBox->SetBoxExtent(FVector(50.0f));
	ControlBox->SetRelativeLocation(FVector(500.0f, 0.0f, 0.0f));
	ControlBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ControlBox->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	ControlBox->RegisterComponent();

	FHitResult BoxHit;
	const bool bBoxHit = TestWorld->LineTraceSingleByChannel(
		BoxHit, FVector(500.0f, 0.0f, 600.0f), FVector(500.0f, 0.0f, -600.0f), ECC_Visibility);
	AddWarning(FString::Printf(TEXT("DIAG controlBox trace=%d"), bBoxHit ? 1 : 0));

	// Diagnose: manueller Trace durch die Kratermitte
	FHitResult DiagHit;
	const bool bDiagHit = TestWorld->LineTraceSingleByChannel(
		DiagHit, FVector(0.0f, 0.0f, 600.0f), FVector(0.0f, 0.0f, -600.0f), ECC_Visibility);
	AddWarning(FString::Printf(TEXT("DIAG terrain trace=%d impact=%s"),
		bDiagHit ? 1 : 0, bDiagHit ? *DiagHit.ImpactPoint.ToString() : TEXT("-")));

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>(FVector(0.0f, 0.0f, 600.0f), FRotator::ZeroRotator);
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	UWormRopeComponent* Rope = Worm->FindComponentByClass<UWormRopeComponent>();
	if (!TestTrue(TEXT("Seil-Komponente vorhanden"), Rope != nullptr))
	{
		VoxelWorld->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Senkrecht in die Kratermitte feuern
	Rope->FireRope(FVector(0.0f, 0.0f, 0.0f));

	TestTrue(TEXT("Seil hat Wrap-Punkt gefunden"), Rope->IsRopeAttached());
	TestTrue(TEXT("SeilLaenge gesetzt"), Rope->GetRopeLength() > 0.0f);

	const FVector Anchor = Rope->GetAnchorPoint();
	AddWarning(FString::Printf(TEXT("DIAG anchor=%s dist=%f"),
		*Anchor.ToString(), FVector::Dist(Anchor, CraterCenter)));

	// Auf flacher Plattform (Oberkante Z=100) traffe der Trace Z~100;
	// mit Krater muss der Anker in der Schuegel deutlich darunter liegen.
	TestTrue(TEXT("Anker unterhalb der Originaloberkante (Krater-Geometrie)"), Anchor.Z < 40.0f);
	TestTrue(TEXT("Anker im Kraterbereich"),
		FVector::Dist(Anchor, CraterCenter) <= 250.0f);

	VoxelWorld->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING