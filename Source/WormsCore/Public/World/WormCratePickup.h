#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormCratePickup.generated.h"

class UWormWeaponDefinition;
class AWormCharacter;
class UStaticMeshComponent;
class USphereComponent;

/**
 * P5.2: Airdrop-Crate mit Fallschirm-Visual.
 * - Spawned bei TurnStart mit konfigurierbarer Wahrscheinlichkeit
 * - Faellt mit begrenzter Geschwindigkeit (Fallschirm)
 * - Implementiert IWormSimulationBlocker waehrend des Fallens
 * - Bei Kollision mit AWormCharacter: Health-Regen oder zufaellige Waffe
 * - Zerstoert bei Kontakt mit Wasser (Sudden Death)
 */
UCLASS()
class WORMSCORE_API AWormCratePickup : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormCratePickup();

	virtual void Tick(float DeltaTime) override;
	virtual bool IsSimulationSettled_Implementation() const override;

	/** Setzt den Fall-Status (Fallschirm aktiv). */
	void SetFalling(bool bInFalling) { bIsFalling = bInFalling; }

	/** True waehrend der Fall-Phase. */
	bool IsFalling() const { return bIsFalling; }

	/** Einsammeln: Health-Regen oder zufaellige Waffe. */
	void Collect(AWormCharacter* Collector);

	/** Zerstoert die Crate (z.B. bei Wasser-Kontakt). */
	void DestroyCrate();

	/** Konfiguriert die Belohnung (Health-Amount oder Waffendefinition). */
	void SetRewardHealth(float InHealthAmount) { RewardHealth = InHealthAmount; RewardWeapon = nullptr; }
	void SetRewardWeapon(UWormWeaponDefinition* InWeapon) { RewardWeapon = InWeapon; RewardHealth = 0.0f; }

protected:
	virtual void PostInitializeComponents() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate")
	TObjectPtr<UStaticMeshComponent> CrateMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate")
	TObjectPtr<UStaticMeshComponent> ParachuteMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crate")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crate")
	float FallSpeed = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crate")
	float RewardHealth = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crate")
	TObjectPtr<UWormWeaponDefinition> RewardWeapon;

private:
	bool bIsFalling = false;
	bool bIsCollecting = false;
	float InitialSpawnZ = 0.0f;

	UFUNCTION()
	void HandleCollision(UPrimitiveComponent* Comp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};