#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

AWormVoxelWorld::AWormVoxelWorld()
{
	PrimaryActorTick.bCanEverTick = false;

	// Chunk-Komponenten hängen an dieser Root (5.8: AttachToActor gibt es nicht mehr)
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);
}

void AWormVoxelWorld::InitializeWorld(const TFunctionRef<void(const FIntVector&, UWormVoxelChunkComponent&)>& ChunkInitializer)
{
	const float ChunkWorldSize = VoxelSize * ChunkSize;
	const FIntVector Half(
		ChunkGridDimensions.X / 2,
		ChunkGridDimensions.Y / 2,
		ChunkGridDimensions.Z / 2);

	for (int32 Z = 0; Z < ChunkGridDimensions.Z; ++Z)
	{
		for (int32 Y = 0; Y < ChunkGridDimensions.Y; ++Y)
		{
			for (int32 X = 0; X < ChunkGridDimensions.X; ++X)
			{
				const FIntVector ChunkIdx(X - Half.X, Y - Half.Y, Z - Half.Z);
				if (GetChunkAtIndex(ChunkIdx) != nullptr)
				{
					continue;
				}

				const FName ChunkName(*FString::Printf(TEXT("VoxelChunk_%d_%d_%d"), ChunkIdx.X, ChunkIdx.Y, ChunkIdx.Z));
				UWormVoxelChunkComponent* Chunk = NewObject<UWormVoxelChunkComponent>(this, ChunkName);
				Chunk->ChunkIndex = ChunkIdx;
				Chunk->OwningWorldActor = this;
				Chunk->RegisterComponent();
				Chunk->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
				Chunk->SetRelativeLocation(FVector(ChunkIdx) * ChunkWorldSize);
				// Mesh als Kollision (Complex-as-Simple); SetMesh refresht automatisch
				Chunk->SetComplexAsSimpleCollisionEnabled(true, false);
				// Ensure collision is enabled so worms/props don't fall through the terrain.
				// The constructor sets QueryAndPhysics but SetComplexAsSimpleCollisionEnabled
				// may reset it; re-assert after setup.
				Chunk->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				Chunk->SetCollisionObjectType(ECC_WorldStatic);
				Chunk->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				Chunk->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
				Chunk->InitEmptyField();

				ChunkSpatialHash.Add(ChunkIdx, Chunk);
				ChunkInitializer(ChunkIdx, *Chunk);
				Chunk->MarkChunkDirty();
			}
		}
	}

	ProcessPendingRebuilds();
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

void AWormVoxelWorld::RegisterVoxelMaterial(UWormVoxelMaterialAsset* Asset)
{
	if (Asset)
	{
		MaterialRegistry.Add(Asset->MaterialId, Asset);
	}
}

UWormVoxelMaterialAsset* AWormVoxelWorld::GetMaterialAsset(int32 MaterialId) const
{
	if (const TObjectPtr<UWormVoxelMaterialAsset>* Found = MaterialRegistry.Find(MaterialId))
	{
		return Found->Get();
	}
	return nullptr;
}

float AWormVoxelWorld::GetMaterialBlastResistance(int32 MaterialId) const
{
	if (const UWormVoxelMaterialAsset* Asset = GetMaterialAsset(MaterialId))
	{
		return Asset->BlastResistance;
	}

	// Builtin-Defaults (kein Bedrock): 0=Air, 1=Grass, 2=Dirt, 3=Rock, 5=Palm, 6=Steel, 7=Barrel, 9=Obsidian.
	switch (MaterialId)
	{
	case 0: return 1.0f;    // Air
	case 1: return 0.2f;    // Grass
	case 2: return 0.5f;    // Dirt
	case 3: return 0.8f;    // Rock
	case 5: return 0.3f;    // Palm (P2.3 Level 1)
	case 6: return 0.6f;    // Steel (P2.3 Level 2 — Stahlträger)
	case 7: return 0.1f;    // Barrel (P2.3 Level 2 — explosive Fässer, leicht explodierbar)
	case 9: return 0.15f;   // Obsidian (P2.3 Level 3 — zerbrechliche Bögen)
	default: return 0.5f;   // Fallback
	}
}

bool AWormVoxelWorld::GetMaterialRopeAttach(int32 MaterialId) const
{
	if (const UWormVoxelMaterialAsset* Asset = GetMaterialAsset(MaterialId))
	{
		return Asset->bAllowRopeAttach;
	}

	// Builtin-Defaults: alle true außer Steel (6), Barrel (7), Obsidian (9).
	return (MaterialId != 6 && MaterialId != 7 && MaterialId != 9);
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

// --- P5.1A: Voxel-Synchronisation (Late-Join + Delta) ---

void AWormVoxelWorld::RecordCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness)
{
	// Server-seitig: Krater anwenden + in Log eintragen.
	TMap<int32, float> EmptyLookup;
	ApplySphericalCrater(WorldCenter, WorldRadius, FalloffSharpness, EmptyLookup);
	CraterCenters.Add(WorldCenter);
	CraterRadii.Add(WorldRadius);
	CraterFalloffSharpness.Add(FalloffSharpness);
}

void AWormVoxelWorld::ApplyCraterFromSync(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness)
{
	// Client-seitig: replizierten Krater deterministisch anwenden.
	TMap<int32, float> EmptyLookup;
	ApplySphericalCrater(WorldCenter, WorldRadius, FalloffSharpness, EmptyLookup);
}