#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StructUtils/InstancedStruct.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormProjectileBase.generated.h"

class UWormBallisticsComponent;
class UWormWeaponDefinition;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnProjectileLanded, const FVector&, LandLocation);

UCLASS()
class WORMSCORE_API AWormProjectileBase : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormProjectileBase();

	virtual bool IsSimulationSettled_Implementation() const override;

	UFUNCTION(BlueprintCallable, Category = "Ballistics")
	void LaunchProjectile(const FVector& InitialVelocity);

	/** Führt die Payloads der Waffendefinition (+ Extra-Payloads) am Einschlagpunkt aus. */
	UFUNCTION(BlueprintCallable, Category = "Weapons")
	void Detonate(const FVector& ImpactPoint);

	/** Sets the shooter pawn so ballistics collision traces can ignore it. */
	void SetShooterForTrajectory(APawn* InShooter);

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TObjectPtr<UWormWeaponDefinition> WeaponDefinition;

	UPROPERTY(EditAnywhere, Category = "Weapon")
	TArray<FInstancedStruct> ExtraPayloads;

	UPROPERTY(BlueprintAssignable, Category = "Ballistics")
	FOnProjectileLanded OnProjectileLanded;

	/** BlueprintNativeEvent-Hook: wird bei Detonation aufgerufen (Audio/VFX/Kamera). */
	UFUNCTION(BlueprintNativeEvent, Category = "Weapons")
	void OnProjectileDetonated(const FVector& ImpactPoint);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ballistics")
	TObjectPtr<UWormBallisticsComponent> BallisticsComponent;

	/** Greybox-Kugel (P5.1: sichtbares Projektil, skaliert ~0.25). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Greybox")
	TObjectPtr<UStaticMeshComponent> GreyboxMesh;

	// --- P5.1A: Replicated Ballistics State ---

	/** Replicated launch velocity (server->clients). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_LaunchVelocity)
	FVector ReplicatedLaunchVelocity = FVector::ZeroVector;

	/** Replicated launch position (server->clients). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_LaunchPosition)
	FVector ReplicatedLaunchPosition = FVector::ZeroVector;

	/** Replicated wind velocity used for this projectile (server->clients). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_WindVelocity)
	FVector ReplicatedWindVelocity = FVector::ZeroVector;

	/** Replicated payload count (server->clients). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_PayloadCount)
	int32 ReplicatedPayloadCount = 0;

	/** Server-side: sync launch state to clients. */
	void SyncLaunchStateToClients(const FVector& LaunchVelocity, const FVector& LaunchPosition, const FVector& WindVelocity);

	UFUNCTION()
	void OnRep_LaunchVelocity();

	UFUNCTION()
	void OnRep_LaunchPosition();

	UFUNCTION()
	void OnRep_WindVelocity();

	UFUNCTION()
	void OnRep_PayloadCount();

	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;

	// --- P5.1A: Public test accessors for replicated properties ---

	FVector GetReplicatedLaunchVelocity() const { return ReplicatedLaunchVelocity; }
	FVector GetReplicatedLaunchPosition() const { return ReplicatedLaunchPosition; }
	FVector GetReplicatedWindVelocity() const { return ReplicatedWindVelocity; }
	int32 GetReplicatedPayloadCount() const { return ReplicatedPayloadCount; }

	/** Test-only: force sync call without role check. */
	void SyncLaunchStateForTest(const FVector& LaunchVelocity, const FVector& LaunchPosition, const FVector& WindVelocity)
	{
		SyncLaunchStateToClients(LaunchVelocity, LaunchPosition, WindVelocity);
	}

private:
	UFUNCTION()
	void HandleHit(const FVector& HitLocation, AActor* HitActor);
};