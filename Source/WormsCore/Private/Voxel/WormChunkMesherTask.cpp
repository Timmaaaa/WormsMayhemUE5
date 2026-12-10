#include "Voxel/WormChunkMesherTask.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Async/Async.h"

FWormChunkMesherTask::FWormChunkMesherTask(
	UWormVoxelChunkComponent* InChunkComponent,
	FVector InChunkWorldOrigin,
	FIntVector InChunkIndex,
	TArray<float> InDensityField,
	TArray<int32> InMaterialIdField,
	TMap<int32, FColor> InMaterialColors,
	float InVoxelSize)
	: ChunkComponent(InChunkComponent)
	, ChunkWorldOrigin(InChunkWorldOrigin)
	, ChunkIndex(InChunkIndex)
	, DensityField(MoveTemp(InDensityField))
	, MaterialIdField(MoveTemp(InMaterialIdField))
	, MaterialColors(MoveTemp(InMaterialColors))
	, VoxelSize(InVoxelSize)
{
}

void FWormChunkMesherTask::DoWork(bool bApplyOnCallingThread)
{
	ResultMesh = MakeUnique<UE::Geometry::FDynamicMesh3>();
	BuildSurfaceNetsMesh(DensityField, VoxelSize, *ResultMesh);

	// Vertex-Colors zuweisen, wenn Material-Farben verfügbar.
	if (!MaterialColors.IsEmpty())
	{
		ResultMesh->EnableVertexColors(FVector3f(1.0f, 1.0f, 1.0f));

		// Pro Vertex: MaterialId der nächsten soliden Zelle ermitteln, SurfaceColor zuweisen.
		const int32 MaxVtxID = ResultMesh->MaxVertexID();
		for (int32 VtxID = 0; VtxID < MaxVtxID; ++VtxID)
		{
			if (!ResultMesh->IsVertex(VtxID))
			{
				continue;
			}

			const FVector VertexPos = ResultMesh->GetVertex(VtxID);
			// Use captured origin (no UObject access on worker thread — MTAccessDetector safe).
			const FVector WorldPos = VertexPos + ChunkWorldOrigin;
			int32 LocalX, LocalY, LocalZ;

			// Inline WorldToLocalVoxel (avoids UObject call on worker thread).
			const FVector LocalPos = WorldPos - ChunkWorldOrigin;
			LocalX = FMath::FloorToInt(LocalPos.X / WormsVoxel::VoxelSize);
			LocalY = FMath::FloorToInt(LocalPos.Y / WormsVoxel::VoxelSize);
			LocalZ = FMath::FloorToInt(LocalPos.Z / WormsVoxel::VoxelSize);
			const bool bInBounds = (LocalX >= 0 && LocalX < WormsVoxel::ChunkSize &&
				LocalY >= 0 && LocalY < WormsVoxel::ChunkSize &&
				LocalZ >= 0 && LocalZ < WormsVoxel::ChunkSize);

			if (bInBounds)
			{
				// MaterialId der Zelle abrufen.
				const int32 Idx = (LocalZ * WormsVoxel::ChunkSize * WormsVoxel::ChunkSize) + (LocalY * WormsVoxel::ChunkSize) + LocalX;
				if (Idx >= 0 && Idx < MaterialIdField.Num())
				{
					const int32 MatId = MaterialIdField[Idx];
					if (const FColor* Color = MaterialColors.Find(MatId))
					{
						ResultMesh->SetVertexColor(VtxID, FVector3f(Color->R / 255.0f, Color->G / 255.0f, Color->B / 255.0f));
						continue;
					}
				}
			}

			// Fallback: Default-Farbe (Grün für Gras).
			ResultMesh->SetVertexColor(VtxID, FVector3f(110.0f / 255.0f, 110.0f / 255.0f, 90.0f / 255.0f));
		}
	}

	if (bApplyOnCallingThread)
	{
		if (UWormVoxelChunkComponent* Chunk = ChunkComponent.Get())
		{
			Chunk->SetMesh(MoveTemp(*ResultMesh));
			Chunk->FinishAsyncRebuild();
		}
		return;
	}

	TUniquePtr<UE::Geometry::FDynamicMesh3> MeshToMove = MoveTemp(ResultMesh);
	TWeakObjectPtr<UWormVoxelChunkComponent> ChunkRef = ChunkComponent;
	AsyncTask(ENamedThreads::GameThread, [ChunkRef, MeshToMove = MoveTemp(MeshToMove)]() mutable
	{
		if (UWormVoxelChunkComponent* Chunk = ChunkRef.Get())
		{
			Chunk->SetMesh(MoveTemp(*MeshToMove));
			Chunk->FinishAsyncRebuild();
		}
	});
}

void FWormChunkMesherTask::BuildSurfaceNetsMesh(
	const TArray<float>& InDensityField,
	float InVoxelSize,
	UE::Geometry::FDynamicMesh3& OutMesh)
{
	constexpr int32 ChunkSize = WormsVoxel::ChunkSize;
	constexpr float SolidThreshold = WormsVoxel::DensitySolidThreshold;

	auto FieldIndex = [](int32 X, int32 Y, int32 Z) -> int32
	{
		return (Z * ChunkSize * ChunkSize) + (Y * ChunkSize) + X;
	};

	auto SampleDensity = [&](int32 X, int32 Y, int32 Z) -> float
	{
		if (X < 0 || X >= ChunkSize || Y < 0 || Y >= ChunkSize || Z < 0 || Z >= ChunkSize)
		{
			return 1.0f; // Outside = empty
		}
		return InDensityField[FieldIndex(X, Y, Z)];
	};

	// Cube-Kanten über die 8 Ecken einer Zelle (Bit 0/1/2 = X/Y/Z-Offset der Ecke)
	static const int32 CubeEdges[12][2] = {
		{0, 1}, {1, 2}, {2, 3}, {3, 0}, // Bottom face
		{4, 5}, {5, 6}, {6, 7}, {7, 4}, // Top face
		{0, 4}, {1, 5}, {2, 6}, {3, 7}  // Vertical
	};

	auto CornerOffset = [](int32 CornerIdx) -> FIntVector
	{
		return FIntVector(
			(CornerIdx & 1) != 0 ? 1 : 0,
			(CornerIdx & 2) != 0 ? 1 : 0,
			(CornerIdx & 4) != 0 ? 1 : 0
		);
	};

	// Phase 1: Pro Zelle mit Vorzeichenwechsel genau ein Vertex; Position =
	// Mittel aller interpolierten Kanten-Schnittpunkte der Zelle.
	TArray<int32> CellVertexIndices;
	CellVertexIndices.Init(INDEX_NONE, ChunkSize * ChunkSize * ChunkSize);

	for (int32 Z = 0; Z < ChunkSize; ++Z)
	{
		for (int32 Y = 0; Y < ChunkSize; ++Y)
		{
			for (int32 X = 0; X < ChunkSize; ++X)
			{
				float CornerDensities[8];
				for (int32 i = 0; i < 8; ++i)
				{
					const FIntVector Offset = CornerOffset(i);
					CornerDensities[i] = SampleDensity(X + Offset.X, Y + Offset.Y, Z + Offset.Z);
				}

				FVector IntersectionSum = FVector::ZeroVector;
				int32 IntersectionCount = 0;

				for (int32 e = 0; e < 12; ++e)
				{
					const float D0 = CornerDensities[CubeEdges[e][0]];
					const float D1 = CornerDensities[CubeEdges[e][1]];

					if ((D0 < SolidThreshold) == (D1 < SolidThreshold))
					{
						continue;
					}

					// Vorzeichenwechsel schließt D0 != D1 aus, Division ist safe
					const float T = (SolidThreshold - D0) / (D1 - D0);

					const FIntVector Off0 = CornerOffset(CubeEdges[e][0]);
					const FIntVector Off1 = CornerOffset(CubeEdges[e][1]);
					const FVector P0(X + Off0.X, Y + Off0.Y, Z + Off0.Z);
					const FVector P1(X + Off1.X, Y + Off1.Y, Z + Off1.Z);

					IntersectionSum += FMath::Lerp(P0, P1, T);
					++IntersectionCount;
				}

				if (IntersectionCount > 0)
				{
					const FVector VertexPos = (IntersectionSum / static_cast<double>(IntersectionCount)) * InVoxelSize;
					CellVertexIndices[FieldIndex(X, Y, Z)] = OutMesh.AppendVertex(VertexPos);
				}
			}
		}
	}

	// Phase 2: Jede Gitterkante mit Vorzeichenwechsel bekommt ein Quad durch die
	// vier umgebenden Zell-Vertices, aufgeteilt in zwei Dreiecke. Die Windung
	// folgt der Festkörper-Seite: liegt fest auf der niedrigen Kanten-Ecke,
	// zeigt die Oberflächennormale in Kantenrichtung (nach außen).
	auto GetCellVertex = [&](int32 CX, int32 CY, int32 CZ) -> int32
	{
		if (CX < 0 || CX >= ChunkSize || CY < 0 || CY >= ChunkSize || CZ < 0 || CZ >= ChunkSize)
		{
			return INDEX_NONE;
		}
		return CellVertexIndices[FieldIndex(CX, CY, CZ)];
	};

	auto AddQuad = [&](int32 V0, int32 V1, int32 V2, int32 V3, bool bFlipWinding)
	{
		if (!bFlipWinding)
		{
			OutMesh.AppendTriangle(V0, V1, V2);
			OutMesh.AppendTriangle(V0, V2, V3);
		}
		else
		{
			OutMesh.AppendTriangle(V0, V2, V1);
			OutMesh.AppendTriangle(V0, V3, V2);
		}
	};

	// Kanten parallel zu X
	for (int32 GX = 0; GX < ChunkSize; ++GX)
	{
		for (int32 GY = 0; GY <= ChunkSize; ++GY)
		{
			for (int32 GZ = 0; GZ <= ChunkSize; ++GZ)
			{
				const float D0 = SampleDensity(GX, GY, GZ);
				const float D1 = SampleDensity(GX + 1, GY, GZ);
				if ((D0 < SolidThreshold) == (D1 < SolidThreshold))
				{
					continue;
				}

				const int32 V00 = GetCellVertex(GX, GY, GZ);
				const int32 Vm1_0 = GetCellVertex(GX, GY - 1, GZ);
				const int32 Vm1_m1 = GetCellVertex(GX, GY - 1, GZ - 1);
				const int32 V0_m1 = GetCellVertex(GX, GY, GZ - 1);
				if (V00 == INDEX_NONE || Vm1_0 == INDEX_NONE || Vm1_m1 == INDEX_NONE || V0_m1 == INDEX_NONE)
				{
					continue;
				}

				AddQuad(V00, Vm1_0, Vm1_m1, V0_m1, D0 >= SolidThreshold);
			}
		}
	}

	// Kanten parallel zu Y
	for (int32 GX = 0; GX <= ChunkSize; ++GX)
	{
		for (int32 GY = 0; GY < ChunkSize; ++GY)
		{
			for (int32 GZ = 0; GZ <= ChunkSize; ++GZ)
			{
				const float D0 = SampleDensity(GX, GY, GZ);
				const float D1 = SampleDensity(GX, GY + 1, GZ);
				if ((D0 < SolidThreshold) == (D1 < SolidThreshold))
				{
					continue;
				}

				const int32 V00 = GetCellVertex(GX, GY, GZ);
				const int32 V0_m1 = GetCellVertex(GX, GY, GZ - 1);
				const int32 Vm1_m1 = GetCellVertex(GX - 1, GY, GZ - 1);
				const int32 Vm1_0 = GetCellVertex(GX - 1, GY, GZ);
				if (V00 == INDEX_NONE || V0_m1 == INDEX_NONE || Vm1_m1 == INDEX_NONE || Vm1_0 == INDEX_NONE)
				{
					continue;
				}

				AddQuad(V00, V0_m1, Vm1_m1, Vm1_0, D0 >= SolidThreshold);
			}
		}
	}

	// Kanten parallel zu Z
	for (int32 GX = 0; GX <= ChunkSize; ++GX)
	{
		for (int32 GY = 0; GY <= ChunkSize; ++GY)
		{
			for (int32 GZ = 0; GZ < ChunkSize; ++GZ)
			{
				const float D0 = SampleDensity(GX, GY, GZ);
				const float D1 = SampleDensity(GX, GY, GZ + 1);
				if ((D0 < SolidThreshold) == (D1 < SolidThreshold))
				{
					continue;
				}

				const int32 V00 = GetCellVertex(GX, GY, GZ);
				const int32 Vm1_0 = GetCellVertex(GX - 1, GY, GZ);
				const int32 Vm1_m1 = GetCellVertex(GX - 1, GY - 1, GZ);
				const int32 V0_m1 = GetCellVertex(GX, GY - 1, GZ);
				if (V00 == INDEX_NONE || Vm1_0 == INDEX_NONE || Vm1_m1 == INDEX_NONE || V0_m1 == INDEX_NONE)
				{
					continue;
				}

				AddQuad(V00, Vm1_0, Vm1_m1, V0_m1, D0 >= SolidThreshold);
			}
		}
	}
}