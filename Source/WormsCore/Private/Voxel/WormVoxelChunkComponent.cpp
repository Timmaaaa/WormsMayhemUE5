#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormChunkMesherTask.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelMaterialAsset.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Async/Async.h"
#include "UObject/ConstructorHelpers.h"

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
					const int32 Idx = FieldIndex(X, Y, Z);
					const int32 MaterialId = MaterialIdField[Idx];
					const float& Density = DensityField[Idx];

					if (MaterialId == 0)
					{
						continue; // Air: unverändert lassen (kein Bedrock, alles Solide zerstörbar)
					}

					float Resistance = 1.0f;
					if (const float* Res = MaterialResistanceLookup.Find(MaterialId))
					{
						Resistance = *Res;
					}

					const float NormDist = FMath::Sqrt(DistSq) / WorldRadius;
					const float CraterStrength = FMath::Exp(-NormDist * NormDist * InverseFalloff * 4.0f);

					// Effektive Schadensskalierung: 1/(BlastResistance) skaliert die Kraterstärke.
					const float EffectiveDamage = CraterStrength / FMath::Max(Resistance, 0.01f);
					DensityField[Idx] = FMath::Max(DensityField[Idx], FMath::Min(1.0f, EffectiveDamage));
				}
			}
		}
	}

	MarkChunkDirty();
}

void UWormVoxelChunkComponent::CopyVoxelFieldsFrom(const UWormVoxelChunkComponent& Source)
{
	if (Source.DensityField.Num() != DensityField.Num())
	{
		InitEmptyField();
	}
	DensityField = Source.DensityField;
	MaterialIdField = Source.MaterialIdField;
	if (!VertexColorMaterial && Source.VertexColorMaterial)
	{
		VertexColorMaterial = Source.VertexColorMaterial;
		SetMaterial(0, VertexColorMaterial);
	}
	MarkChunkDirty();
}

void UWormVoxelChunkComponent::ApplyAdditiveBrush(const FVector& WorldCenter, float WorldRadius, int32 MaterialId)
{
	const float RadiusSq = WorldRadius * WorldRadius;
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
					const int32 Idx = FieldIndex(X, Y, Z);
					const float NormDist = FMath::Sqrt(DistSq) / FMath::Max(1.0f, WorldRadius);
					const float AddStrength = (1.0f - NormDist) * 2.0f;
					DensityField[Idx] = FMath::Max(DensityField[Idx] - AddStrength, -1.0f);
					if (DensityField[Idx] <= WormsVoxel::DensitySolidThreshold && MaterialIdField[Idx] == 0)
					{
						MaterialIdField[Idx] = FMath::Max(1, MaterialId);
					}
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

	// Material-Farben aus Registry laden (falls World verfügbar).
	TMap<int32, FColor> MaterialColorMap;
	if (const AActor* Owner = GetOwner())
	{
		if (const AWormVoxelWorld* VoxelWorld = Cast<AWormVoxelWorld>(Owner))
		{
			for (int32 MatId = 0; MatId <= 9; ++MatId)
			{
				if (const UWormVoxelMaterialAsset* Asset = VoxelWorld->GetMaterialAsset(MatId))
				{
					MaterialColorMap.Add(MatId, Asset->SurfaceColor);
				}
				else
				{
					// Builtin-Defaults (kein Bedrock).
					switch (MatId)
					{
					case 0: MaterialColorMap.Add(MatId, FColor(0, 0, 0)); break;        // Air
					case 1: MaterialColorMap.Add(MatId, FColor(110, 110, 90)); break;   // Grass
					case 2: MaterialColorMap.Add(MatId, FColor(139, 90, 43)); break;    // Dirt
					case 3: MaterialColorMap.Add(MatId, FColor(128, 128, 128)); break;  // Rock
					case 5: MaterialColorMap.Add(MatId, FColor(76, 153, 0)); break;     // Palm
					case 6: MaterialColorMap.Add(MatId, FColor(160, 170, 180)); break;  // Steel
					case 7: MaterialColorMap.Add(MatId, FColor(200, 60, 40)); break;    // Barrel
					case 9: MaterialColorMap.Add(MatId, FColor(45, 25, 65)); break;     // Obsidian
					}
				}
			}
		}
	}

	// MTAccessDetector fix: copy fields by value into the task on the GameThread
	// so the worker thread never touches the live TArray data.
	// Capture cached origin on the GameThread so the worker thread never
	// touches the UObject (MTAccessDetector: ChunkComponent->GetChunkWorldOrigin()).
	const FVector CapturedChunkOrigin = CachedChunkOrigin;

	FWormChunkMesherTask* Task = new FWormChunkMesherTask(
		this,
		CapturedChunkOrigin,
		ChunkIndex,
		DensityField,   // by-value copy (TArray copy ctor)
		MaterialIdField, // by-value copy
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
	FWormChunkMesherTask Task(this, CachedChunkOrigin, ChunkIndex, DensityField, MaterialIdField, {}, WormsVoxel::VoxelSize);
	Task.DoWork(true);
	bBuildInProgress = false;
	// SetMesh deferred the collision; rebuild immediately for traces.
	UpdateCollision(false);
	// Ensure collision remains active after mesh rebuild so worms land on terrain.
	SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
}

void UWormVoxelChunkComponent::FinishAsyncRebuild()
{
	bBuildInProgress = false;
	// SetMesh hat die Kollision nur als Pending markiert; jetzt aufbauen.
	UpdateCollision(false);
	// Re-assert collision after mesh rebuild so terrain blocks worms/props.
	SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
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

void UWormVoxelChunkComponent::InitializeFromDensityFunction(const TFunctionRef<float(const FVector&)>& DensityFunc,
	const TFunctionRef<int32(const FVector&)>* MaterialFunc)
{
	// P5.1: VertexColor-Material zuweisen, damit Grass/Dirt/Rock sichtbar sind.
	// Lazy-load ueber StaticLoadObject (sicherer als ConstructorHelpers in Test-Kontext).
	if (!VertexColorMaterial)
	{
		UObject* Found = StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Game/Materials/M_VoxelTerrain.M_VoxelTerrain"));
		if (Found)
		{
			VertexColorMaterial = Cast<UMaterialInterface>(Found);
		}
	}
	if (VertexColorMaterial)
	{
		SetMaterial(0, VertexColorMaterial);
	}

	// Origin muss vor dem Sampling stehen: LocalVoxelToWorld haengt daran.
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
				if (MaterialFunc)
				{
					MaterialIdField[Idx] = (*MaterialFunc)(WorldPos);
				}
				else
				{
					MaterialIdField[Idx] = DensityField[Idx] < WormsVoxel::DensitySolidThreshold ? 1 : 0;
				}
			}
		}
	}
}