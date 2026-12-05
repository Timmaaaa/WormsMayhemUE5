#include "Movement/WormRopeComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

UWormRopeComponent::UWormRopeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormRopeComponent::FireRope(const FVector& TargetLocation)
{
	WrapPoints.Reset();
	CurrentRopeLength = 0.0f;
	bIsRopeAttached = true;

	TraceAndWrapRope(TargetLocation);

	if (WrapPoints.Num() > 0)
	{
		PrimaryComponentTick.bCanEverTick = true;
	}
}

void UWormRopeComponent::DetachRope()
{
	bIsRopeAttached = false;
	WrapPoints.Reset();
	CurrentRopeLength = 0.0f;
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormRopeComponent::AdjustLength(float NewLength)
{
	CurrentRopeLength = FMath::Max(0.0f, NewLength);
}

void UWormRopeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsRopeAttached && WrapPoints.Num() > 0)
	{
		SolvePendulumConstraint(DeltaTime);
	}
}

void UWormRopeComponent::TraceAndWrapRope(const FVector& TargetLocation)
{
	const AActor* OwnerActor = GetOwner();
	FVector TraceStart = OwnerActor ? OwnerActor->GetActorLocation() : FVector::ZeroVector;
	FVector TraceDir = (TargetLocation - TraceStart).GetSafeNormal();
	float TracedDist = 0.0f;

	FHitResult Hit;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceStart + TraceDir * 5000.0f, ECC_Visibility, QueryParams);
	if (bHit)
	{
		WrapPoints.Add(Hit.ImpactPoint);
		TracedDist = FVector::Dist(TraceStart, Hit.ImpactPoint);
	}

	CurrentRopeLength = TracedDist;
}

void UWormRopeComponent::SolvePendulumConstraint(float /*DeltaTime*/)
{
	// Analytical wrapping pendulum constraint applied to owner movement
}