#include "Weapons/WormPayloadEffect.h"
#include "Movement/WormCharacter.h"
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
			// P5.1A: RecordCrater (server-only) statt ApplySphericalCrater (nur lokale Simulation).
			if (VoxelWorld->HasAuthority())
			{
				VoxelWorld->RecordCrater(ImpactPoint, CraterRadius, FalloffSharpness);
			}
			else
			{
				// Client-seitig: Krater nur lokal anwenden (kein Log-Eintrag).
				VoxelWorld->ApplySphericalCrater(ImpactPoint, CraterRadius, FalloffSharpness, TMap<int32, float>());
			}
			break;
		}
	}

	// Flächenschaden + Knockback: Wuermer im Splash-Radius erleiden Schaden mit
	// Distanz-Falloff und werden weggeschleudert (vollstaendige Explosion am
	// Einschlag, nicht nur Terrain-Verformung).
	for (TActorIterator<AWormCharacter> It(World); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (!Worm || Worm->Health <= 0.0f)
		{
			continue;
		}

		const float Distance = FVector::Dist(Worm->GetActorLocation(), ImpactPoint);
		if (Distance > Radius)
		{
			continue;
		}

		const float Falloff = Radius > 0.0f ? FMath::Clamp(1.0f - Distance / Radius, 0.0f, 1.0f) : 1.0f;
		Worm->ApplyKnockbackExplosion(ImpactPoint, KnockbackForce, Damage * Falloff);
	}
}

void FWormKnockbackPayload::Execute(const FVector& ImpactPoint, AActor* Instigator) const
{
	UWorld* World = Instigator ? Instigator->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	for (TActorIterator<AWormCharacter> It(World); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (!Worm || Worm->Health <= 0.0f)
		{
			continue;
		}

		const float Distance = FVector::Dist(Worm->GetActorLocation(), ImpactPoint);
		if (Distance > Radius)
		{
			continue;
		}

		const float Falloff = Radius > 0.0f ? FMath::Clamp(1.0f - Distance / Radius, 0.0f, 1.0f) : 1.0f;
		Worm->ApplyKnockbackExplosion(ImpactPoint, KnockbackForce, Damage * Falloff);
	}
}

void FWormClusterPayload::Execute(const FVector& ImpactPoint, AActor* /*Instigator*/) const
{
	// Spawn submunitions
}

void FWormStatusPayload::Execute(const FVector& ImpactPoint, AActor* Instigator) const
{
	UWorld* World = Instigator ? Instigator->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	for (TActorIterator<AWormCharacter> It(World); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (!Worm || Worm->Health <= 0.0f)
		{
			continue;
		}

		if (Radius > 0.0f && FVector::Dist(Worm->GetActorLocation(), ImpactPoint) > Radius)
		{
			continue;
		}

		Worm->ApplyStatusEffect(StatusTag, Duration, TickDamage);
	}
}