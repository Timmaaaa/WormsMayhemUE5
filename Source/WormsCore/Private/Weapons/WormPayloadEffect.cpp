#include "Weapons/WormPayloadEffect.h"
#include "Voxel/WormVoxelWorld.h"
#include "EngineUtils.h"

void FWormCraterPayload::Execute(const FVector& ImpactPoint, AActor* Instigator) const
{
	// Die Welt kommt vom Instigator (z.B. dem Projectile, das den Payload ausloest);
	// ohne Instigator gibt es keinen Kontext, in dem der Krater wirken koennte.
	UWorld* World = Instigator ? Instigator->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	for (TActorIterator<AWormVoxelWorld> It(World); It; ++It)
	{
		AWormVoxelWorld* VoxelWorld = *It;
		if (VoxelWorld)
		{
			VoxelWorld->ApplySphericalCrater(ImpactPoint, CraterRadius, FalloffSharpness, TMap<int32, float>());
			break;
		}
	}
}

void FWormKnockbackPayload::Execute(const FVector& ImpactPoint, AActor* /*Instigator*/) const
{
	// Apply radial knockback force
}

void FWormClusterPayload::Execute(const FVector& ImpactPoint, AActor* /*Instigator*/) const
{
	// Spawn submunitions
}

void FWormStatusPayload::Execute(const FVector& ImpactPoint, AActor* /*Instigator*/) const
{
	// Apply status effect to nearby actors
}