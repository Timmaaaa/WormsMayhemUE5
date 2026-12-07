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

	// Jetpack
	void ActivateJetpack();
	void DeactivateJetpack();

	// Parachute
	void ActivateParachute();
	void DeactivateParachute();

	UFUNCTION(BlueprintPure, Category = "Worms|Movement")
	bool IsJetpackActive() const { return bJetpackActive; }

	UFUNCTION(BlueprintPure, Category = "Worms|Movement")
	bool IsParachuteActive() const { return bParachuteActive; }

	UFUNCTION(BlueprintPure, Category = "Worms|Movement")
	float GetJetpackFuel() const { return JetpackFuel; }

	UFUNCTION(BlueprintPure, Category = "Worms|Movement")
	float GetJetpackMaxFuel() const { return JetpackMaxFuel; }

	/** Setzt die Parachute-Dämpfung auf den Auslöse-Zustand zurück (PeakFallSpeed-Reset). */
	void ResetParachuteDrag() { bParachuteDeploying = true; }

protected:
	void PhysNinjaRope(float DeltaTime, int32 Iterations);
	void PhysJetpack(float DeltaTime, int32 Iterations);
	void PhysParachute(float DeltaTime, int32 Iterations);

private:
	bool bJetpackActive = false;
	bool bParachuteActive = false;

	/** True zwischen Parachute-Aktivierung und erreichter Terminal Velocity (Deploy-Phase). */
	bool bParachuteDeploying = false;

	float JetpackThrust = 1200.0f;
	float JetpackFuel = 100.0f;
	float JetpackMaxFuel = 100.0f;
	float JetpackFuelDrainRate = 30.0f;
	float JetpackRechargeRate = 10.0f;

	float ParachuteTerminalVelocity = -200.0f;
	float ParachuteDragCoefficient = 0.95f;

	static constexpr uint8 CMOVE_NinjaRope = 100;
	static constexpr uint8 CMOVE_Jetpack = 101;
	static constexpr uint8 CMOVE_Parachute = 102;
};