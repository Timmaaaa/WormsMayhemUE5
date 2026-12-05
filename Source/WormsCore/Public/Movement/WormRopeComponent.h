#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WormRopeComponent.generated.h"

UCLASS(ClassGroup=(Worms), meta=(BlueprintSpawnableComponent))
class WORMSCORE_API UWormRopeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWormRopeComponent();

	void FireRope(const FVector& TargetLocation);
	void DetachRope();
	void AdjustLength(float NewLength);

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(Transient)
	TArray<FVector> WrapPoints;

	float CurrentRopeLength = 0.0f;
	bool bIsRopeAttached = false;

	void TraceAndWrapRope(const FVector& TargetLocation);
	void SolvePendulumConstraint(float DeltaTime);
};