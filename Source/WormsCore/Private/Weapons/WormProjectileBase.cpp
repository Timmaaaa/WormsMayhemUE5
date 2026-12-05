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
}

bool AWormProjectileBase::IsSimulationSettled_Implementation() const
{
	return false; // Projectile is still in flight
}