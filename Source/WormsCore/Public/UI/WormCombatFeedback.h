#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WormCombatFeedback.generated.h"

class UNiagaraSystem;
class UCameraShakeBase;
class APlayerController;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageNumberSpawned, FVector, WorldLocation, float, DamageAmount);

/**
 * P2.1 Combat-Juice: Zentrale VFX/Camera-Shake/Damage-Number-Spawn-Logik.
 *
 * Wird von AWormGameMode instantiiert (oder als Actor in der Map geplacet).
 * Hoert auf Payload-Detonation + Worm-Schaden und spawnt:
 * - Niagara-Partikel (Explosion, Rauch)
 * - Camera-Shake (PlayerController)
 * - UI-Damage-Numbers (Delegate an HUD)
 */
UCLASS()
class WORMSCORE_API AWormCombatFeedback : public AActor
{
	GENERATED_BODY()

public:
	AWormCombatFeedback();

	virtual void BeginPlay() override;

	/** Spawnt Explosion-VFX + Camera-Shake an ImpactPoint. */
	UFUNCTION(BlueprintCallable, Category = "Combat|FX")
	void SpawnExplosionEffects(const FVector& ImpactPoint, float Intensity = 1.0f);

	/** Spawnt Damage-Number-Widget an WorldLocation. */
	UFUNCTION(BlueprintCallable, Category = "Combat|FX")
	void SpawnDamageNumber(const FVector& WorldLocation, float DamageAmount);

	/** Delegate: Damage-Number gespawned (HUD kann eigene Widgets spawnen). */
	UPROPERTY(BlueprintAssignable, Category = "Combat|FX")
	FOnDamageNumberSpawned OnDamageNumberSpawned;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|FX")
	TObjectPtr<UNiagaraSystem> ExplosionNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|FX")
	TSubclassOf<UCameraShakeBase> ExplosionCameraShake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|FX")
	float CameraShakeRadius = 2000.0f;

protected:
	/** Cached PlayerController-Referenz (aus GameMode->GetWorld()->GetFirstPlayerController()). */
	UPROPERTY()
	TWeakObjectPtr<APlayerController> CachedPlayerController;
};