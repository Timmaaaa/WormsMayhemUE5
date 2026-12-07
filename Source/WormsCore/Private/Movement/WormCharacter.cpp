#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "InputCoreTypes.h"
#include "GameFramework/CharacterMovementComponent.h"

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

	// Out-of-bounds: Worm dropped below kill plane; eliminate immediately.
	if (GetActorLocation().Z < KillZ)
	{
		Health = 0.0f;
		Die(this);
		return;
	}

	switch (MoveComp->MovementMode)
	{
	case MOVE_Falling:
		if (!bFalling)
		{
			bFalling = true;
			bIsFalling = true;
			FallStartZ = GetActorLocation().Z;
			LastFallZ = FallStartZ;
			PeakFallSpeed = 0.0f;
		}
		LastFallZ = GetActorLocation().Z;
		PeakFallSpeed = FMath::Max(PeakFallSpeed, -MoveComp->Velocity.Z);
		break;

	case MOVE_Walking:
	case MOVE_NavWalking:
	case MOVE_Swimming:
		if (bFalling)
		{
			ProcessFallDamage();
			bFalling = false;
			bIsFalling = false;
			bIsKnockedBack = false;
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

bool AWormCharacter::IsSimulationSettled_Implementation() const
{
	if (bIsKnockedBack)
	{
		return false;
	}

	if (bIsFalling)
	{
		return false;
	}

	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (MoveComp && MoveComp->MovementMode == MOVE_Falling)
	{
		return false;
	}

	return true;
}

void AWormCharacter::ApplyKnockbackExplosion(const FVector& ImpactPoint, float KnockbackForce, float Damage)
{
	if (Health <= 0.0f)
	{
		return;
	}

	const FVector ToWorm = GetActorLocation() - ImpactPoint;
	const float DistanceSq = ToWorm.SizeSquared();
	const float MaxRadiusSq = FMath::Square(2000.0f);
	if (DistanceSq > MaxRadiusSq)
	{
		return;
	}

	// Radial falloff: full damage at contact, zero at max range.
	const float Distance = FMath::Sqrt(DistanceSq);
	const float Falloff = FMath::Clamp(1.0f - Distance / 2000.0f, 0.0f, 1.0f);
	const float AppliedDamage = Damage * Falloff;

	if (AppliedDamage > 0.0f)
	{
		ApplyDamage(AppliedDamage, this);
	}

	// Launch impulse along the radial direction; upward bias so worms fly.
	const FVector Direction = ToWorm.GetSafeNormal();
	const FVector UpwardBias(0.0f, 0.0f, 0.5f);
	const FVector Impulse = (Direction + UpwardBias).GetSafeNormal() * KnockbackForce;

	// Direct velocity set for immediate, tick-independent response: LaunchCharacter's pending
	// launch is only consumed on the next movement tick and is a no-op in worlds without
	// ticking movement (e.g. headless automation). LaunchCharacter still provides the
	// movement-mode transition and the OnLaunched event; override semantics keep values identical.
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->Velocity = Impulse;
	}
	LaunchCharacter(Impulse, true, true);
	bIsKnockedBack = true;
	bFalling = false;
	bIsFalling = true;
	PeakFallSpeed = 0.0f;
}

void AWormCharacter::ApplyStatusEffect(const FGameplayTag& StatusTag, float Duration, float TickDamage)
{
	FWormActiveStatus* Existing = ActiveStatuses.FindByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });

	if (Existing)
	{
		Existing->RemainingDuration = FMath::Max(Existing->RemainingDuration, Duration);
		Existing->TickDamage = FMath::Max(Existing->TickDamage, TickDamage);
		return;
	}

	FWormActiveStatus NewStatus;
	NewStatus.StatusTag = StatusTag;
	NewStatus.RemainingDuration = Duration;
	NewStatus.TickDamage = TickDamage;
	ActiveStatuses.Add(NewStatus);
}

bool AWormCharacter::HasActiveStatus(const FGameplayTag& StatusTag) const
{
	return ActiveStatuses.ContainsByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });
}

float AWormCharacter::GetStatusRemainingDuration(const FGameplayTag& StatusTag) const
{
	const FWormActiveStatus* Found = ActiveStatuses.FindByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });
	return Found ? Found->RemainingDuration : 0.0f;
}

void AWormCharacter::ProcessStatusEffects()
{
	for (FWormActiveStatus& Status : ActiveStatuses)
	{
		if (Status.TickDamage > 0.0f)
		{
			ApplyDamage(Status.TickDamage, this);
		}
		Status.RemainingDuration -= 1.0f;
	}

	ActiveStatuses.RemoveAllSwap([](const FWormActiveStatus& S) { return S.RemainingDuration <= 0.0f; });
}

void AWormCharacter::ProcessFallDamage()
{
	// Peak-fall-speed model: damage scales with speed above safe threshold.
	if (PeakFallSpeed <= SafeFallSpeed)
	{
		return;
	}

	const float ExcessSpeed = PeakFallSpeed - SafeFallSpeed;
	const float Damage = ExcessSpeed * 0.05f * FallDamageMultiplier;

	if (Damage > 0.0f)
	{
		ApplyDamage(Damage, this);
		OnFallDamage.Broadcast(Damage, this);
	}

	PeakFallSpeed = 0.0f;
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
	OnDeath.Broadcast(this);
	OnDeathNative.Broadcast(this);
	SetLifeSpan(3.0f);
}