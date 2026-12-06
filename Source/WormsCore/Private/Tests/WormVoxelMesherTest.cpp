#include "Voxel/WormChunkMesherTask.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Misc/AutomationTest.h"
#include "DynamicMesh/DynamicMesh3.h"

using UE::Geometry::FIndex3i;

#if !UE_BUILD_SHIPPING

namespace
{
	/** Füllt ein 16^3-Dichtefeld mit einer kugelförmigen Festkörper-Region (Dichte -1). */
	void FillSphereField(TArray<float>& OutField, double Radius)
	{
		constexpr int32 ChunkSize = WormsVoxel::ChunkSize;
		OutField.SetNum(ChunkSize * ChunkSize * ChunkSize);

		const FVector Center(8.0, 8.0, 8.0);
		const double RadiusSq = Radius * Radius;

		for (int32 Z = 0; Z < ChunkSize; ++Z)
		{
			for (int32 Y = 0; Y < ChunkSize; ++Y)
			{
				for (int32 X = 0; X < ChunkSize; ++X)
				{
					const float Density = (FVector(X, Y, Z) - Center).SizeSquared() < RadiusSq ? -1.0f : 1.0f;
					OutField[(Z * ChunkSize * ChunkSize) + (Y * ChunkSize) + X] = Density;
				}
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormSurfaceNetsEmptyFieldTest,
	"Worms.Voxel.Mesher.SurfaceNets.EmptyField",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormSurfaceNetsEmptyFieldTest::RunTest(const FString& Parameters)
{
	TArray<float> Field;
	Field.Init(1.0f, WormsVoxel::ChunkSize * WormsVoxel::ChunkSize * WormsVoxel::ChunkSize);

	UE::Geometry::FDynamicMesh3 Mesh;
	FWormChunkMesherTask::BuildSurfaceNetsMesh(Field, WormsVoxel::VoxelSize, Mesh);

	TestEqual(TEXT("Leeres Feld erzeugt keine Vertices"), Mesh.VertexCount(), 0);
	TestEqual(TEXT("Leeres Feld erzeugt keine Dreiecke"), Mesh.TriangleCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormSurfaceNetsSolidSphereTest,
	"Worms.Voxel.Mesher.SurfaceNets.SolidSphere",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormSurfaceNetsSolidSphereTest::RunTest(const FString& Parameters)
{
	TArray<float> Field;
	FillSphereField(Field, 6.0);

	UE::Geometry::FDynamicMesh3 Mesh;
	FWormChunkMesherTask::BuildSurfaceNetsMesh(Field, WormsVoxel::VoxelSize, Mesh);

	const int32 VertexCount = Mesh.VertexCount();
	const int32 TriangleCount = Mesh.TriangleCount();

	if (!TestTrue(TEXT("Kugel erzeugt Vertices"), VertexCount > 0))
	{
		return false;
	}
	if (!TestTrue(TEXT("Kugel erzeugt Dreiecke"), TriangleCount > 0))
	{
		return false;
	}

	// Euler-Charakteristik einer geschlossenen kugelartigen Oberfläche: V - E + F = 2
	TSet<uint64> EdgeKeys;
	EdgeKeys.Reserve(TriangleCount * 3);

	const FVector WorldCenter = FVector(8.0, 8.0, 8.0) * WormsVoxel::VoxelSize;
	bool bIndicesValid = true;
	bool bAllOutward = true;

	for (int32 TriID = 0; TriID < TriangleCount; ++TriID)
	{
		const FIndex3i Tri = Mesh.GetTriangle(TriID);

		if (Tri.A < 0 || Tri.A >= VertexCount || Tri.B < 0 || Tri.B >= VertexCount || Tri.C < 0 || Tri.C >= VertexCount)
		{
			bIndicesValid = false;
			continue;
		}

		const int32 Ids[3] = { Tri.A, Tri.B, Tri.C };
		for (int32 e = 0; e < 3; ++e)
		{
			const int32 Idx0 = Ids[e];
			const int32 Idx1 = Ids[(e + 1) % 3];
			const uint64 Key = (static_cast<uint64>(FMath::Min(Idx0, Idx1)) << 32)
				| static_cast<uint32>(FMath::Max(Idx0, Idx1));
			EdgeKeys.Add(Key);
		}

		const FVector P0 = Mesh.GetVertex(Tri.A);
		const FVector P1 = Mesh.GetVertex(Tri.B);
		const FVector P2 = Mesh.GetVertex(Tri.C);
		const FVector Normal = FVector::CrossProduct(P1 - P0, P2 - P0);
		const FVector Centroid = (P0 + P1 + P2) / 3.0;

		if (FVector::DotProduct(Normal, Centroid - WorldCenter) <= 0.0)
		{
			bAllOutward = false;
		}
	}

	TestTrue(TEXT("Alle Dreiecks-Indizes gültig"), bIndicesValid);
	TestEqual(TEXT("Euler-Charakteristik V-E+F == 2 (geschlossene Kugeloberfläche)"),
		VertexCount - EdgeKeys.Num() + TriangleCount, 2);
	TestTrue(TEXT("Alle Flächennormale zeigen nach außen"), bAllOutward);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormSurfaceNetsFullySolidTest,
	"Worms.Voxel.Mesher.SurfaceNets.FullySolid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormSurfaceNetsFullySolidTest::RunTest(const FString& Parameters)
{
	TArray<float> Field;
	Field.Init(-1.0f, WormsVoxel::ChunkSize * WormsVoxel::ChunkSize * WormsVoxel::ChunkSize);

	UE::Geometry::FDynamicMesh3 Mesh;
	FWormChunkMesherTask::BuildSurfaceNetsMesh(Field, WormsVoxel::VoxelSize, Mesh);

	TestTrue(TEXT("Vollständig gefülltes Feld erzeugt Grenzflächen-Dreiecke"), Mesh.TriangleCount() > 0);
	return true;
}

#endif // !UE_BUILD_SHIPPING