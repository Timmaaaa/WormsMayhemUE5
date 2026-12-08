#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormWeaponDefinition.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Engine/World.h"

AWormProjectileBase::AWormProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	BallisticsComponent = CreateDefaultSubobject<UWormBallisticsComponent>(TEXT("BallisticsComponent"));
}

void AWormProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	if (BallisticsComponent)
	{
		BallisticsComponent->OnProjectileHit.AddDynamic(this, &AWormProjectileBase::HandleHit);

		// Paket C: identische Wind-/Gravitationsparameter wie die Ballistik-Vorschau.
		// WindInfluence kommt aus der Waffendefinition (Fallback 1.0), falls gesetzt.
		const float WindInfluenceValue = (WeaponDefinition && WeaponDefinition->WindInfluence != 0.0f)
			? WeaponDefinition->WindInfluence : 1.0f;
		if (AWormGameMode* GameMode = GetWorld() ? Cast<AWormGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
		{
			BallisticsComponent->SetWind(GameMode->WindVelocity, WindInfluenceValue);
			if (GameMode->ActiveScheme)
			{
				BallisticsComponent->SetGravityScale(GameMode->ActiveScheme->GravityScale);
			}
		}
	}
}

void AWormProjectileBase::LaunchProjectile(const FVector& InitialVelocity)
{
	if (BallisticsComponent)
	{
		BallisticsComponent->Launch(InitialVelocity);
	}
}

bool AWormProjectileBase::IsSimulationSettled_Implementation() const
{
	if (BallisticsComponent)
	{
		return !BallisticsComponent->IsInFlight();
	}
	return true;
}

void AWormProjectileBase::HandleHit(const FVector& HitLocation, AActor* /*HitActor*/)
{
	Detonate(HitLocation);
}

void AWormProjectileBase::Detonate(const FVector& ImpactPoint)
{
	auto ExecutePayloads = [this, ImpactPoint](const TArray<FInstancedStruct>& Payloads)
	{
		for (const FInstancedStruct& Payload : Payloads)
		{
			if (const FWormPayloadEffect* Effect = Payload.GetPtr<FWormPayloadEffect>())
			{
				Effect->Execute(ImpactPoint, this);
			}
		}
	};

	if (WeaponDefinition)
	{
		ExecutePayloads(WeaponDefinition->OnDetonatePayloads);
	}
	ExecutePayloads(ExtraPayloads);

	OnProjectileLanded.Broadcast(ImpactPoint);
	OnProjectileDetonated(ImpactPoint);
}

void AWormProjectileBase::OnProjectileDetonated_Implementation(const FVector& ImpactPoint)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}