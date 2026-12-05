#include "Weapons/WormBallisticsComponent.h"

UWormBallisticsComponent::UWormBallisticsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormBallisticsComponent::SimulateFlight(float DeltaTime, const FVector& InitialVelocity, const FVector& Gravity, const FVector& Wind)
{
	float RemainingTime = DeltaTime;

	while (RemainingTime > 0.0f)
	{
		const float StepTime = FMath::Min(RemainingTime, SubstepDeltaTime);

		FVector CurrentVelocity = InitialVelocity;
		FVector Acceleration = Gravity + (Wind * 0.1f); // Simple wind scaling

		CurrentVelocity += Acceleration * StepTime;
		// Update position...

		RemainingTime -= StepTime;
	}
}