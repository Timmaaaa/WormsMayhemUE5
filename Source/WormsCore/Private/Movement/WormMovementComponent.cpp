#include "Movement/WormMovementComponent.h"

UWormMovementComponent::UWormMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWormMovementComponent::ActivateJetpack()
{
	if (bJetpackActive)
	{
		return;
	}

	bJetpackActive = true;
	SetMovementMode(MOVE_Custom, CMOVE_Jetpack);
}

void UWormMovementComponent::DeactivateJetpack()
{
	bJetpackActive = false;
	if (CustomMovementMode == CMOVE_Jetpack)
	{
		SetMovementMode(MOVE_Falling);
	}
}

void UWormMovementComponent::ActivateParachute()
{
	if (bParachuteActive)
	{
		return;
	}

	bParachuteActive = true;
	bParachuteDeploying = true;
	SetMovementMode(MOVE_Custom, CMOVE_Parachute);
}

void UWormMovementComponent::DeactivateParachute()
{
	bParachuteActive = false;
	if (CustomMovementMode == CMOVE_Parachute)
	{
		SetMovementMode(MOVE_Falling);
	}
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
	if (DeltaTime <= 0.0f || Iterations <= 0)
	{
		return;
	}

	const float StepTime = DeltaTime / static_cast<float>(Iterations);
	for (int32 i = 0; i < Iterations && UpdatedComponent; ++i)
	{
		const FVector CurrentLocation = UpdatedComponent->GetComponentLocation();
		const FVector CurrentVelocity = Velocity;

		FVector NewLocation = CurrentLocation;
		FVector NewVelocity = CurrentVelocity;

		NewVelocity.Z += GetGravityZ() * StepTime;

		NewLocation += NewVelocity * StepTime;

		if (NewLocation.Z <= CurrentLocation.Z)
		{
			NewLocation.Z = CurrentLocation.Z;
			NewVelocity.Z = 0.0f;
			SetMovementMode(MOVE_Walking);
		}

		UpdatedComponent->MoveComponent(NewLocation - CurrentLocation, UpdatedComponent->GetComponentQuat(), false, nullptr, MOVECOMP_NoFlags, ETeleportType::None);
		Velocity = NewVelocity;
	}
}

void UWormMovementComponent::PhysJetpack(float DeltaTime, int32 Iterations)
{
	if (DeltaTime <= 0.0f || Iterations <= 0)
	{
		return;
	}

	if (!bJetpackActive || JetpackFuel <= 0.0f)
	{
		DeactivateJetpack();
		return;
	}

	const float StepTime = DeltaTime / static_cast<float>(Iterations);
	JetpackFuel -= JetpackFuelDrainRate * DeltaTime;
	JetpackFuel = FMath::Max(0.0f, JetpackFuel);

	for (int32 i = 0; i < Iterations && UpdatedComponent; ++i)
	{
		FVector NewVelocity = Velocity;
		NewVelocity.Z += JetpackThrust * StepTime;
		NewVelocity.Z += GetGravityZ() * StepTime;

		Velocity = NewVelocity;
	}
}

void UWormMovementComponent::PhysParachute(float DeltaTime, int32 Iterations)
{
	if (DeltaTime <= 0.0f || Iterations <= 0)
	{
		return;
	}

	const float StepTime = DeltaTime / static_cast<float>(Iterations);

	for (int32 i = 0; i < Iterations && UpdatedComponent; ++i)
	{
		FVector NewVelocity = Velocity;
		NewVelocity.Z += GetGravityZ() * StepTime;

		// Terminal-Velocity-Lerp greift erst unterhalb der Grenze (sonst bremst er
		// den freien Fall waehrend der Deploy-Phase).
		if (NewVelocity.Z < ParachuteTerminalVelocity)
		{
			bParachuteDeploying = false;
			NewVelocity.Z = FMath::Lerp(NewVelocity.Z, ParachuteTerminalVelocity, 1.0f - ParachuteDragCoefficient);
		}

		Velocity = NewVelocity;
	}
}