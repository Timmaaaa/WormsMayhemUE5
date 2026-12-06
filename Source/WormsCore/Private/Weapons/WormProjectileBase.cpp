#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"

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
	OnProjectileLanded.Broadcast(HitLocation);
}