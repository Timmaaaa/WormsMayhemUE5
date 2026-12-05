#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"

AWormCharacter::AWormCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	RopeComponent = CreateDefaultSubobject<UWormRopeComponent>(TEXT("RopeComponent"));
}

void AWormCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AWormCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AWormCharacter::EquipWeapon(AActor* /*WeaponActor*/)
{
	// Logic for equipping a weapon tool
}