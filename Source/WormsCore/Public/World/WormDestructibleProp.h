#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormDestructibleProp.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UBoxComponent;
class UNiagaraComponent;
class UCameraShakeBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPropDestroyed, AWormDestructibleProp*, DestroyedProp);

UENUM()
enum class EPropType : uint8
{
	OilBarrel,
	ProximityMine,
	SupplyCrate
};

/**
 * P2.1: Interaktive Level-Props.
 * - Explodierende Oelfässer (Kettenreaktionen + Feuer-Payload)
 * - Annaeherungsminen (proximity-triggered explosion)
 * - Implementiert IWormSimulationBlocker waehrend Explosion-Delay
 */
UCLASS()
class WORMSCORE_API AWormDestructibleProp : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormDestructibleProp();

	virtual void Tick(float DeltaTime) override;
	virtual bool IsSimulationSettled_Implementation() const override;

	/** Typ des Props (Oel Fass, Mine, etc.). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	EPropType PropType = EPropType::OilBarrel;

	/** Explosion-Schaden (wenn Prop explodiert). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	float ExplosionDamage = 50.0f;

	/** Explosion-Radius (Kettenreaktion). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	float ExplosionRadius = 300.0f;

	/** Feuer-Payload (brennt nach Explosion, DoT). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	bool bIgnitesOnExplosion = true;

	/** Delay vor Explosion (Sekunden). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	float ExplosionDelay = 0.5f;

	/** Manuelle Explosion ausloesen (z.B. durch Schaden oder Annaeherung). */
	void TriggerExplosion();

	/** Nimmt Schaden und explodiert wenn Health <= 0. */
	void ApplyPropDamage(float Damage, AActor* DamageCauser);

	UPROPERTY(BlueprintAssignable, Category = "Prop")
	FOnPropDestroyed OnPropDestroyed;

protected:
	virtual void PostInitializeComponents() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UStaticMeshComponent> PropMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UBoxComponent> ProximityBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Prop")
	TObjectPtr<UNiagaraComponent> ExplosionFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prop")
	float Health = 30.0f;

private:
	bool bExploding = false;
	bool bExploded = false;
	float ExplosionTimer = 0.0f;

	void Explode();
	void ApplyExplosionToSurroundings();

	UFUNCTION()
	void HandleCollision(UPrimitiveComponent* Comp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector OtherBodyIndex, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleProximityBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};