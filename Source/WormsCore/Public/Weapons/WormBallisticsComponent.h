#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WormBallisticsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnProjectileHit, const FVector&, HitLocation, AActor*, HitActor);

UCLASS(ClassGroup=(Worms), meta=(BlueprintSpawnableComponent))
class WORMSCORE_API UWormBallisticsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWormBallisticsComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void Launch(const FVector& InitialVelocity);

	UPROPERTY(BlueprintAssignable, Category = "Ballistics")
	FOnProjectileHit OnProjectileHit;

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	bool IsInFlight() const { return bInFlight; }

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	FVector GetCurrentVelocity() const { return CurrentVelocity; }

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	FVector GetCurrentPosition() const { return CurrentPosition; }

private:
	void PerformSubstep(float StepTime, const FVector& Gravity, const FVector& Wind);
	void HandleHit(const FHitResult& Hit);

	UPROPERTY(Transient)
	bool bInFlight = false;

	UPROPERTY(Transient)
	FVector CurrentVelocity = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector CurrentPosition = FVector::ZeroVector;

	float WindInfluenceScale = 0.1f;
	static constexpr float SubstepDeltaTime = 1.0f / 120.0f;
};