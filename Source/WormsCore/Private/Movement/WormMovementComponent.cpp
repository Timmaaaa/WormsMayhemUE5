#include "Movement/WormMovementComponent.h"

UWormMovementComponent::UWormMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	Super::PhysCustom(DeltaTime, Iterations);

	switch (CustomMovementMode)
	{
	case CMOVE_NinjaRope:
		PhysNinjaRope(DeltaTime, Iterations);
		break;
	case CMOVE_Jetpack:
		PhysJetpack(DeltaTime, Iterations);
		break;
	case CMOVE_Parachute:
		PhysParachute(DeltaTime, Iterations);
		break;
	default:
		break;
	}
}

void UWormMovementComponent::UpdateComponentVelocity()
{
	Super::UpdateComponentVelocity();
}

void UWormMovementComponent::PhysNinjaRope(float DeltaTime, int32 Iterations)
{
	// Analytic rope pendulum solver handled by RopeComponent
}

void UWormMovementComponent::PhysJetpack(float DeltaTime, int32 Iterations)
{
	// Upward thrust applied
}

void UWormMovementComponent::PhysParachute(float DeltaTime, int32 Iterations)
{
	// Air resistance / slow fall
}