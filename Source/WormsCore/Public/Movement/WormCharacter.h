#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "WormCharacter.generated.h"

class UWormMovementComponent;
class UWormRopeComponent;
class UWormWeaponToolBase;
class USpringArmComponent;
class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageTaken, float, DamageAmount, AActor*, DamageCauser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDeath);

UCLASS()
class WORMSCORE_API AWormCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AWormCharacter();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team")
	int32 TeamIndex = 0;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDeath OnDeath;

	UFUNCTION(BlueprintCallable, Category = "Worms|Health")
	void ApplyDamage(float Damage, AActor* DamageCauser = nullptr);

	void EquipWeapon(AActor* WeaponActor);

	UFUNCTION(BlueprintPure, Category = "Worms")
	AActor* GetEquippedWeapon() const { return EquippedWeapon; }

	UFUNCTION(BlueprintCallable, Category = "Worms|Camera")
	void SetAimMode(bool bInAimMode);

	UFUNCTION(BlueprintPure, Category = "Worms|Camera")
	bool IsAimMode() const { return bAimMode; }

protected:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UWormRopeComponent> RopeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> AimCamera;

private:
	void ProcessFallDamage();
	void Die(AActor* DamageCauser);
	void ToggleAimMode();

	bool bAimMode = false;

	UPROPERTY()
	TObjectPtr<AActor> EquippedWeapon;

	float FallDamageMultiplier = 1.0f;
	float LastFallZ = 0.0f;
	float FallStartZ = 0.0f;
	bool bFalling = false;
};