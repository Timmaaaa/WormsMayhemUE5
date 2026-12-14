#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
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

	UFUNCTION(BlueprintPure, Category = "Worms|Rope")
	bool IsRopeAttached() const { return bIsRopeAttached; }

	UFUNCTION(BlueprintPure, Category = "Worms|Rope")
	float GetRopeLength() const { return CurrentRopeLength; }

	UFUNCTION(BlueprintPure, Category = "Worms|Rope")
	FVector GetAnchorPoint() const { return AnchorPoint; }

	/** P5.1A: Replication accessors. */
	void SetAnchorPoint(const FVector& NewAnchor) { AnchorPoint = NewAnchor; }
	void SetCurrentRopeLength(float NewLength) { CurrentRopeLength = NewLength; }
	void UpdateRopeVisuals();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(Transient)
	TArray<FVector> WrapPoints;

	/** Greybox-Visualisierung der aktiven Seil-Segmente (P5.1). */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> RopeSegmentInstances;

	FVector AnchorPoint = FVector::ZeroVector;
	float CurrentRopeLength = 0.0f;
	bool bIsRopeAttached = false;

	float RopeStiffness = 0.85f;
	float RopeDamping = 0.15f;

	void TraceAndWrapRope(const FVector& TargetLocation);
	void SolvePendulumConstraint(float DeltaTime);
};