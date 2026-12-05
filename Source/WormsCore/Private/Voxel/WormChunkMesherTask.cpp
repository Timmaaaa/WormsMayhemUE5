#include "Voxel/WormChunkMesherTask.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "Async/Async.h"

FWormChunkMesherTask::FWormChunkMesherTask(
	UWormVoxelChunkComponent* InChunkComponent,
	FIntVector InChunkIndex,
	TArray<float> InDensityField,
	TArray<int32> InMaterialIdField,
	TMap<int32, FColor> InMaterialColors,
	float InVoxelSize)
	: ChunkComponent(InChunkComponent)
	, ChunkIndex(InChunkIndex)
	, DensityField(MoveTemp(InDensityField))
	, MaterialIdField(MoveTemp(InMaterialIdField))
	, MaterialColors(MoveTemp(InMaterialColors))
	, VoxelSize(InVoxelSize)
{
}

void FWormChunkMesherTask::DoWork()
{
	BuildSurfaceNetsMesh();
	if (ResultMesh.IsValid())
	{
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
}

void FWormChunkMesherTask::BuildSurfaceNetsMesh()
{
	constexpr int32 GridSize = WormsVoxel::ChunkSize + 1; // 17^3 corner grid
	const int32 FieldStride = WormsVoxel::ChunkSize;

	auto FieldIndexLocal = [](int32 X, int32 Y, int32 Z) -> int32
	{
		return (Z * FieldStride * FieldStride) + (Y * FieldStride) + X;
	};

	auto SampleDensity = [&](int32 X, int32 Y, int32 Z) -> float
	{
		if (X < 0 || X >= FieldStride || Y < 0 || Y >= FieldStride || Z < 0 || Z >= FieldStride)
		{
			return 1.0f; // Outside = empty
		}
		return DensityField[FieldIndexLocal(X, Y, Z)];
	};

	auto IsSolid = [&](int32 X, int32 Y, int32 Z) -> bool
	{
		return SampleDensity(X, Y, Z) < WormsVoxel::DensitySolidThreshold;
	};

	// Edge table: cube edge pairs for surface nets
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

	// Allocate mesh
	ResultMesh = MakeUnique<UE::Geometry::FDynamicMesh3>();
	UE::Geometry::FDynamicMesh3& Mesh = *ResultMesh;

	// Process each cell (16^3)
	for (int32 Z = 0; Z < WormsVoxel::ChunkSize; ++Z)
	{
		for (int32 Y = 0; Y < WormsVoxel::ChunkSize; ++Y)
		{
			for (int32 X = 0; X < WormsVoxel::ChunkSize; ++X)
			{
				// Sample 8 corners of this cell
				float CornerDensities[8];
				for (int32 i = 0; i < 8; ++i)
				{
					FIntVector Offset = CornerOffset(i);
					CornerDensities[i] = SampleDensity(X + Offset.X, Y + Offset.Y, Z + Offset.Z);
				}

				// Count sign changes on edges
				int32 SignChangeCount = 0;
				FVector EdgeIntersectionPoints[12];
				int32 EdgeIntersectionMask = 0;

				for (int32 e = 0; e < 12; ++e)
				{
					int32 v0 = CubeEdges[e][0];
					int32 v1 = CubeEdges[e][1];
					float d0 = CornerDensities[v0];
					float d1 = CornerDensities[v1];

					// Check if edge crosses isosurface
					if ((d0 < WormsVoxel::DensitySolidThreshold) != (d1 < WormsVoxel::DensitySolidThreshold))
					{
						// Linear interpolation
						float t = 0.5f;
						if (FMath::IsNearlyZero(d0 - d1))
						{
							t = 0.5f;
						}
						else
						{
							t = (WormsVoxel::DensitySolidThreshold - d0) / (d1 - d0);
						}

						// Interpolate position
						FIntVector Off0 = CornerOffset(v0);
						FIntVector Off1 = CornerOffset(v1);
						FVector P0 = FVector(X + Off0.X, Y + Off0.Y, Z + Off0.Z) * VoxelSize;
						FVector P1 = FVector(X + Off1.X, Y + Off1.Y, Z + Off1.Z) * VoxelSize;
						EdgeIntersectionPoints[e] = FMath::Lerp(P0, P1, t);
						EdgeIntersectionMask |= (1 << e);
						++SignChangeCount;
					}
				}

				// If exactly 2 edges intersect, create a quad (surface net vertex)
				if (SignChangeCount == 2)
				{
					// Find the two edges
					int32 EdgeIndices[2];
					int32 Count = 0;
					for (int32 e = 0; e < 12; ++e)
					{
						if (EdgeIntersectionMask & (1 << e))
						{
							EdgeIndices[Count++] = e;
							if (Count == 2) break;
						}
					}

					// Average the two intersection points
					FVector VertexPos = (EdgeIntersectionPoints[EdgeIndices[0]] + EdgeIntersectionPoints[EdgeIndices[1]]) * 0.5f;

					// Add vertex (color/vertex-attribute API does not exist on FDynamicMesh3 in 5.8;
					// material colors will be applied per-face once triangle connectivity is implemented)
					Mesh.AppendVertex(VertexPos);
				}
			}
		}
	}

	// TODO: Connect vertices into triangles (not implemented - needs edge adjacency)
}