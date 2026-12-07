#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormCharacter.generated.h"

class UWormMovementComponent;
class UWormRopeComponent;
class UWormWeaponToolBase;
class USpringArmComponent;
class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageTaken, float, DamageAmount, AActor*, DamageCauser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeath, AWormCharacter*, DeadWorm);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDeathNative, AWormCharacter*);

/** Aktiver Statuseffekt eines Wurms (z. B. Gift-DoT, Feuer). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormActiveStatus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag StatusTag;

	/** Restdauer in Sekunden; wird in TurnEnd-State abgebaut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RemainingDuration = 0.0f;

	/** DoT-Schaden pro TurnEnd-Tick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TickDamage = 0.0f;
};

UCLASS()
class WORMSCORE_API AWormCharacter : public ACharacter, public IWormSimulationBlocker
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

	/** Solange true: Wurm wurde weggeschleudert, Simulation nicht settled. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Knockback")
	bool bIsKnockedBack = false;

	/** True while the character is in MOVE_Falling (set from Tick; test hook available). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Knockback")
	bool bIsFalling = false;

	/** Current fall damage multiplier; wired from AWormGameMode's ActiveScheme. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Health")
	float FallDamageMultiplier = 1.0f;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDeath OnDeath;

	/** Native (non-dynamic) death delegate for C++/test listeners. */
	FOnDeathNative OnDeathNative;

	/** Fired when fall damage dealt; GameMode uses it to abort the player's turn. */
	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDamageTaken OnFallDamage;

	UFUNCTION(BlueprintCallable, Category = "Worms|Health")
	void ApplyDamage(float Damage, AActor* DamageCauser = nullptr);

	void EquipWeapon(AActor* WeaponActor);

	UFUNCTION(BlueprintPure, Category = "Worms")
	AActor* GetEquippedWeapon() const { return EquippedWeapon; }

	UFUNCTION(BlueprintCallable, Category = "Worms|Camera")
	void SetAimMode(bool bInAimMode);

	UFUNCTION(BlueprintPure, Category = "Worms|Camera")
	bool IsAimMode() const { return bAimMode; }

	/** Applies radial damage + launch impulse from an explosion at ImpactPoint. */
	void ApplyKnockbackExplosion(const FVector& ImpactPoint, float KnockbackForce, float Damage);

	/** Applies a status effect (e.g. poison DoT) evaluated at TurnEnd. */
	void ApplyStatusEffect(const FGameplayTag& StatusTag, float Duration, float TickDamage);

	/** Called by UWormTurnStateTurnEnd; applies DoT damage and ticks durations down. */
	void ProcessStatusEffects();

	UFUNCTION(BlueprintPure, Category = "Worms|Status")
	bool HasActiveStatus(const FGameplayTag& StatusTag) const;

	UFUNCTION(BlueprintPure, Category = "Worms|Status")
	float GetStatusRemainingDuration(const FGameplayTag& StatusTag) const;

	virtual bool IsSimulationSettled_Implementation() const override;

protected:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	// --- Test-Hooks (headless Automation; Tick/Physik in Testwelten nicht antreibbar) ---
public:
	void SetPeakFallSpeedForTest(float Speed) { PeakFallSpeed = Speed; }
	void SetFallingForTest(bool bInFalling) { bFalling = bInFalling; bIsFalling = bInFalling; }
	void TriggerLandedForTest() { ProcessFallDamage(); }
	void CheckKillZForTest() { if (GetActorLocation().Z < KillZ) { Health = 0.0f; Die(this); } }
protected:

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

	float LastFallZ = 0.0f;
	float FallStartZ = 0.0f;
	bool bFalling = false;

	/** Maximum downward speed observed during the current fall (cm/s). */
	float PeakFallSpeed = 0.0f;

	/** Minimum peak fall speed that causes damage (cm/s). */
	float SafeFallSpeed = 850.0f;

	/** Out-of-bounds kill plane; worms below this Z are eliminated. */
	float KillZ = -500.0f;

	/** Active status effects, ticked down at TurnEnd. */
	UPROPERTY()
	TArray<FWormActiveStatus> ActiveStatuses;
};