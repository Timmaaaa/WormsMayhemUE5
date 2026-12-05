#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WormBallisticsComponent.generated.h"

UCLASS(ClassGroup=(Worms), meta=(BlueprintSpawnableComponent))
class WORMSCORE_API UWormBallisticsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWormBallisticsComponent();

	void SimulateFlight(float DeltaTime, const FVector& InitialVelocity, const FVector& Gravity, const FVector& Wind);

private:
	static constexpr float SubstepDeltaTime = 1.0f / 120.0f;
};