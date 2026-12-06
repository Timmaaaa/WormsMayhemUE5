#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormChunkMesherTask.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Async/Async.h"

UWormVoxelChunkComponent::UWormVoxelChunkComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// Complex-as-Simple wird NICHT hier gesetzt: SetComplexAsSimpleCollisionEnabled
	// intern NewObject ohne Name, was im Konstruktur (CDO) fatal ist.
	// Setting passiert in AWormVoxelWorld::InitializeWorld nach RegisterComponent.
	SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetCollisionObjectType(ECC_WorldStatic);
	// Default-Response ist Ignore: Ballistik/Seil tracen ECC_Visibility — Terrain muss blocken
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void UWormVoxelChunkComponent::SetVoxelDensity(int32 LocalX, int32 LocalY, int32 LocalZ, float Density, int32 MaterialId)
{
	if (LocalX < 0 || LocalX >= WormsVoxel::ChunkSize ||
		LocalY < 0 || LocalY >= WormsVoxel::ChunkSize ||
		LocalZ < 0 || LocalZ >= WormsVoxel::ChunkSize)
	{
		return;
	}

	const int32 Idx = FieldIndex(LocalX, LocalY, LocalZ);
	DensityField[Idx] = Density;
	MaterialIdField[Idx] = MaterialId;
}

bool UWormVoxelChunkComponent::GetVoxelDensity(int32 LocalX, int32 LocalY, int32 LocalZ, float& OutDensity, int32& OutMaterialId) const
{
	if (LocalX < 0 || LocalX >= WormsVoxel::ChunkSize ||
		LocalY < 0 || LocalY >= WormsVoxel::ChunkSize ||
		LocalZ < 0 || LocalZ >= WormsVoxel::ChunkSize)
	{
		return false;
	}

	const int32 Idx = FieldIndex(LocalX, LocalY, LocalZ);
	OutDensity = DensityField[Idx];
	OutMaterialId = MaterialIdField[Idx];
	return true;
}

void UWormVoxelChunkComponent::ApplyCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness,
	const TMap<int32, float>& MaterialResistanceLookup)
{
	const float RadiusSq = WorldRadius * WorldRadius;
	const float InverseFalloff = 1.0f / FMath::Max(0.01f, FalloffSharpness);

	for (int32 Z = 0; Z < WormsVoxel::ChunkSize; ++Z)
	{
		for (int32 Y = 0; Y < WormsVoxel::ChunkSize; ++Y)
		{
			for (int32 X = 0; X < WormsVoxel::ChunkSize; ++X)
			{
				const FVector VoxelWorld = LocalVoxelToWorld(X, Y, Z);
				const float DistSq = FVector::DistSquared(VoxelWorld, WorldCenter);

				if (DistSq < RadiusSq)
				{
					const float NormDist = FMath::Sqrt(DistSq) / WorldRadius;
					const float CraterStrength = FMath::Exp(-NormDist * NormDist * InverseFalloff * 4.0f);

					const int32 Idx = FieldIndex(X, Y, Z);
					float& Density = DensityField[Idx];
					const int32 MaterialId = MaterialIdField[Idx];

					float Resistance = 1.0f;
					if (const float* Res = MaterialResistanceLookup.Find(MaterialId))
					{
						Resistance = *Res;
					}

					Density = FMath::Min(Density + CraterStrength * Resistance, 1.0f);
				}
			}
		}
	}

	MarkChunkDirty();
}

void UWormVoxelChunkComponent::MarkChunkDirty()
{
	bPendingRebuild = true;
}

void UWormVoxelChunkComponent::TriggerAsyncRebuild()
{
	if (bBuildInProgress || !bPendingRebuild)
	{
		return;
	}

	bBuildInProgress = true;
	bPendingRebuild = false;

	TMap<int32, FColor> MaterialColorMap;
	// TODO: Populate MaterialColorMap from loaded UWormVoxelMaterialAsset

	FWormChunkMesherTask* Task = new FWormChunkMesherTask(
		this,
		ChunkIndex,
		DensityField,
		MaterialIdField,
		MoveTemp(MaterialColorMap),
		WormsVoxel::VoxelSize
	);

	AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [Task]()
	{
		Task->DoWork();
		delete Task;
	});
}

void UWormVoxelChunkComponent::RebuildMeshSync()
{
	FWormChunkMesherTask Task(this, ChunkIndex, DensityField, MaterialIdField, {}, WormsVoxel::VoxelSize);
	Task.DoWork(true);
	bBuildInProgress = false;
	// SetMesh defered die Kollision; fuer Traces sofort aufbauen
	UpdateCollision(false);
}

void UWormVoxelChunkComponent::FinishAsyncRebuild()
{
	bBuildInProgress = false;
	// SetMesh hat die Kollision nur als Pending markiert; jetzt aufbauen
	UpdateCollision(false);
	if (bDirtyDuringBuild)
	{
		bDirtyDuringBuild = false;
		TriggerAsyncRebuild();
	}
}

FVector UWormVoxelChunkComponent::LocalVoxelToWorld(int32 LocalX, int32 LocalY, int32 LocalZ) const
{
	return CachedChunkOrigin + FVector(LocalX * WormsVoxel::VoxelSize, LocalY * WormsVoxel::VoxelSize, LocalZ * WormsVoxel::VoxelSize);
}

bool UWormVoxelChunkComponent::WorldToLocalVoxel(const FVector& WorldPos, int32& OutX, int32& OutY, int32& OutZ) const
{
	const FVector LocalPos = WorldPos - CachedChunkOrigin;
	OutX = FMath::FloorToInt(LocalPos.X / WormsVoxel::VoxelSize);
	OutY = FMath::FloorToInt(LocalPos.Y / WormsVoxel::VoxelSize);
	OutZ = FMath::FloorToInt(LocalPos.Z / WormsVoxel::VoxelSize);

	return (OutX >= 0 && OutX < WormsVoxel::ChunkSize &&
		OutY >= 0 && OutY < WormsVoxel::ChunkSize &&
		OutZ >= 0 && OutZ < WormsVoxel::ChunkSize);
}

FVector UWormVoxelChunkComponent::GetChunkOrigin() const
{
	return CachedChunkOrigin;
}

void UWormVoxelChunkComponent::InitEmptyField()
{
	DensityField.SetNumZeroed(WormsVoxel::ChunkSize * WormsVoxel::ChunkSize * WormsVoxel::ChunkSize);
	MaterialIdField.SetNumZeroed(DensityField.Num());

	const AActor* OwnerActor = GetOwner();
	CachedChunkOrigin = OwnerActor != nullptr
		? OwnerActor->GetActorLocation() + GetRelativeLocation()
		: FVector::ZeroVector;
}

void UWormVoxelChunkComponent::InitializeFromDensityFunction(const TFunctionRef<float(const FVector&)>& DensityFunc)
{
	// Origin muss vor dem Sampling stehen: LocalVoxelToWorld hängt daran.
	InitEmptyField();

	for (int32 Z = 0; Z < WormsVoxel::ChunkSize; ++Z)
	{
		for (int32 Y = 0; Y < WormsVoxel::ChunkSize; ++Y)
		{
			for (int32 X = 0; X < WormsVoxel::ChunkSize; ++X)
			{
				const FVector WorldPos = LocalVoxelToWorld(X, Y, Z);
				const int32 Idx = FieldIndex(X, Y, Z);
				DensityField[Idx] = DensityFunc(WorldPos);
				MaterialIdField[Idx] = 1; // Default material
			}
		}
	}
}