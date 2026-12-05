#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

AWormVoxelWorld::AWormVoxelWorld()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormVoxelWorld::InitializeWorld(const TFunctionRef<void(const FIntVector&, UWormVoxelChunkComponent&)>& ChunkInitializer)
{
	// TODO: Iterate over chunk grid and initialize each chunk
}

void AWormVoxelWorld::ApplySphericalCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness,
	const TMap<int32, float>& MaterialResistanceLookup)
{
	// Find all chunks in crater radius
	const int32 MinChunkX = FMath::FloorToInt((WorldCenter.X - WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).X) / (VoxelSize * ChunkSize));
	const int32 MaxChunkX = FMath::FloorToInt((WorldCenter.X + WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).X) / (VoxelSize * ChunkSize));
	const int32 MinChunkY = FMath::FloorToInt((WorldCenter.Y - WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).Y) / (VoxelSize * ChunkSize));
	const int32 MaxChunkY = FMath::FloorToInt((WorldCenter.Y + WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).Y) / (VoxelSize * ChunkSize));
	const int32 MinChunkZ = FMath::FloorToInt((WorldCenter.Z - WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).Z) / (VoxelSize * ChunkSize));
	const int32 MaxChunkZ = FMath::FloorToInt((WorldCenter.Z + WorldRadius - GetChunkWorldOrigin(FIntVector::ZeroValue).Z) / (VoxelSize * ChunkSize));

	for (int32 Z = MinChunkZ; Z <= MaxChunkZ; ++Z)
	{
		for (int32 Y = MinChunkY; Y <= MaxChunkY; ++Y)
		{
			for (int32 X = MinChunkX; X <= MaxChunkX; ++X)
			{
				const FIntVector ChunkIdx(X, Y, Z);
				if (UWormVoxelChunkComponent* Chunk = GetChunkAtIndex(ChunkIdx))
				{
					Chunk->ApplyCrater(WorldCenter, WorldRadius, FalloffSharpness, MaterialResistanceLookup);
				}
			}
		}
	}

	ProcessPendingRebuilds();
}

bool AWormVoxelWorld::HasPendingChunkRebuilds() const
{
	for (const auto& Pair : ChunkSpatialHash)
	{
		if (Pair.Value && Pair.Value->IsPendingRebuild())
		{
			return true;
		}
	}
	return false;
}

UWormVoxelChunkComponent* AWormVoxelWorld::GetChunkAtWorldPos(const FVector& WorldPos) const
{
	const FIntVector ChunkIdx = WorldPosToChunkIndex(WorldPos);
	return GetChunkAtIndex(ChunkIdx);
}

UWormVoxelChunkComponent* AWormVoxelWorld::GetChunkAtIndex(const FIntVector& ChunkIndex) const
{
	if (const TObjectPtr<UWormVoxelChunkComponent>* Found = ChunkSpatialHash.Find(ChunkIndex))
	{
		return Found->Get();
	}
	return nullptr;
}

void AWormVoxelWorld::ProcessPendingRebuilds()
{
	for (const auto& Pair : ChunkSpatialHash)
	{
		if (UWormVoxelChunkComponent* Chunk = Pair.Value.Get())
		{
			if (Chunk->IsPendingRebuild())
			{
				Chunk->TriggerAsyncRebuild();
			}
		}
	}
}

void AWormVoxelWorld::BeginPlay()
{
	Super::BeginPlay();
}

FIntVector AWormVoxelWorld::WorldPosToChunkIndex(const FVector& WorldPos) const
{
	const FVector LocalPos = WorldPos - GetActorLocation();
	return FIntVector(
		FMath::FloorToInt(LocalPos.X / (VoxelSize * ChunkSize)),
		FMath::FloorToInt(LocalPos.Y / (VoxelSize * ChunkSize)),
		FMath::FloorToInt(LocalPos.Z / (VoxelSize * ChunkSize))
	);
}

FVector AWormVoxelWorld::GetChunkWorldOrigin(const FIntVector& ChunkIndex) const
{
	return GetActorLocation() + FVector(
		ChunkIndex.X * VoxelSize * ChunkSize,
		ChunkIndex.Y * VoxelSize * ChunkSize,
		ChunkIndex.Z * VoxelSize * ChunkSize
	);
}