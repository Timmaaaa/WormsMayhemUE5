#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "WormMovementComponent.generated.h"

UCLASS()
class WORMSCORE_API UWormMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UWormMovementComponent();

	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void UpdateComponentVelocity() override;

protected:
	void PhysNinjaRope(float DeltaTime, int32 Iterations);
	void PhysJetpack(float DeltaTime, int32 Iterations);
	void PhysParachute(float DeltaTime, int32 Iterations);

private:
	static constexpr uint8 CMOVE_NinjaRope = 100;
	static constexpr uint8 CMOVE_Jetpack = 101;
	static constexpr uint8 CMOVE_Parachute = 102;
};