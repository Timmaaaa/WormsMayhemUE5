#include "Weapons/WormPayloadEffect.h"

void FWormCraterPayload::Execute(const FVector& ImpactPoint, AActor* /*Instigator*/) const
{
	// Apply crater to voxel world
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