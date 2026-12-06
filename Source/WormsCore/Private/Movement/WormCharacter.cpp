#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"
#include "Weapons/WormWeaponToolBase.h"

AWormCharacter::AWormCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	RopeComponent = CreateDefaultSubobject<UWormRopeComponent>(TEXT("RopeComponent"));
}

void AWormCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	switch (MoveComp->MovementMode)
	{
	case MOVE_Falling:
		if (!bFalling)
		{
			bFalling = true;
			FallStartZ = GetActorLocation().Z;
			LastFallZ = FallStartZ;
		}
		LastFallZ = GetActorLocation().Z;
		break;

	case MOVE_Walking:
	case MOVE_NavWalking:
	case MOVE_Swimming:
		if (bFalling)
		{
			ProcessFallDamage();
			bFalling = false;
		}
		break;

	default:
		break;
	}
}

void AWormCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AWormCharacter::EquipWeapon(AActor* WeaponActor)
{
	EquippedWeapon = WeaponActor;

	if (EquippedWeapon)
	{
		EquippedWeapon->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
}

void AWormCharacter::ProcessFallDamage()
{
	const float FallDistance = FallStartZ - LastFallZ;
	if (FallDistance <= 0.0f)
	{
		return;
	}

	// Safe fall threshold: no damage below 300 units
	constexpr float SafeFallDistance = 300.0f;
	if (FallDistance <= SafeFallDistance)
	{
		return;
	}

	const float ExcessDistance = FallDistance - SafeFallDistance;
	const float Damage = ExcessDistance * 0.1f * FallDamageMultiplier;

	if (Damage > 0.0f)
	{
		ApplyDamage(Damage, this);
	}
}

void AWormCharacter::ApplyDamage(float Damage, AActor* DamageCauser)
{
	if (Health <= 0.0f || Damage <= 0.0f)
	{
		return;
	}

	Health = FMath::Max(0.0f, Health - Damage);
	OnDamageTaken.Broadcast(Damage, DamageCauser);

	if (Health <= 0.0f)
	{
		Die(DamageCauser);
	}
}

void AWormCharacter::Die(AActor* /*DamageCauser*/)
{
	OnDeath.Broadcast();
	SetLifeSpan(3.0f);
}