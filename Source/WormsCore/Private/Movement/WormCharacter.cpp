#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"

AWormCharacter::AWormCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	RopeComponent = CreateDefaultSubobject<UWormRopeComponent>(TEXT("RopeComponent"));

	bUseControllerRotationYaw = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(false);
	CameraBoom->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
	CameraBoom->TargetArmLength = 700.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->ProbeSize = 34.0f;

	AimCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("AimCamera"));
	AimCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	AimCamera->SetFieldOfView(90.0f);
}

void AWormCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (CameraBoom)
	{
		const float TargetArmLength = bAimMode ? 350.0f : 700.0f;
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLength, DeltaTime, 8.0f);

		if (AimCamera)
		{
			const float TargetFOV = bAimMode ? 60.0f : 90.0f;
			AimCamera->SetFieldOfView(FMath::FInterpTo(AimCamera->FieldOfView, TargetFOV, DeltaTime, 8.0f));
		}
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

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AWormCharacter::ToggleAimMode);
	}
}

void AWormCharacter::ToggleAimMode()
{
	SetAimMode(!bAimMode);
}

void AWormCharacter::SetAimMode(bool bInAimMode)
{
	bAimMode = bInAimMode;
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