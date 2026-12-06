#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormWeaponDefinition.h"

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
}