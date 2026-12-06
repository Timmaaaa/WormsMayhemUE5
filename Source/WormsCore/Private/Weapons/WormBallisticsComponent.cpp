#include "Weapons/WormBallisticsComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

UWormBallisticsComponent::UWormBallisticsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWormBallisticsComponent::Launch(const FVector& InitialVelocity)
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn)
	{
		CurrentPosition = OwnerPawn->GetActorLocation();
	}

	CurrentVelocity = InitialVelocity;
	bInFlight = true;
}

void UWormBallisticsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInFlight)
	{
		return;
	}

	const FVector Gravity = GetWorld()->GetGravityZ() * FVector::UpVector;

	const FVector Wind = FVector::ZeroVector;

	float RemainingTime = DeltaTime;
	while (RemainingTime > 0.0f && bInFlight)
	{
		const float StepTime = FMath::Min(RemainingTime, SubstepDeltaTime);
		PerformSubstep(StepTime, Gravity, Wind);
		RemainingTime -= StepTime;
	}
}

void UWormBallisticsComponent::PerformSubstep(float StepTime, const FVector& Gravity, const FVector& Wind)
{
	const FVector Acceleration = Gravity + (Wind * WindInfluenceScale);

	CurrentVelocity += Acceleration * StepTime;
	const FVector NewPosition = CurrentPosition + CurrentVelocity * StepTime;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	FHitResult Hit;
	bool bBlockingHit = GetWorld()->LineTraceSingleByChannel(
		Hit, CurrentPosition, NewPosition, ECC_Visibility, QueryParams);

	if (bBlockingHit)
	{
		HandleHit(Hit);
		return;
	}

	CurrentPosition = NewPosition;
	if (APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		OwnerPawn->SetActorLocation(CurrentPosition, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void UWormBallisticsComponent::HandleHit(const FHitResult& Hit)
{
	bInFlight = false;
	CurrentPosition = Hit.ImpactPoint;
	OnProjectileHit.Broadcast(Hit.ImpactPoint, Hit.GetActor());
}