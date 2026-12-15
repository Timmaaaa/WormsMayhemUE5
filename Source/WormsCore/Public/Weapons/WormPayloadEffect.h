#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"
#include "WormPayloadEffect.generated.h"

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormPayloadEffect
{
	GENERATED_BODY()

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const {}
};

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormCraterPayload : public FWormPayloadEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CraterRadius = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float FalloffSharpness = 1.0f;

	/** Flächenschaden: Wuermer im Splash-Radius erleiden Schaden mit Distanz-Falloff. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 30.0f;

	/** Maximaler Radius (cm) fuer Splash-Schaden/Knockback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Radius = 450.0f;

	/** Knockback-Staerke fuer getroffene Wuermer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float KnockbackForce = 900.0f;

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormKnockbackPayload : public FWormPayloadEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float KnockbackForce = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 25.0f;

	/** Maximum radius (cm) at which worms are affected; beyond this, no effect. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Radius = 400.0f;

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormClusterPayload : public FWormPayloadEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ClusterCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> SubmunitionClass;

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormStatusPayload : public FWormPayloadEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag StatusTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Duration = 5.0f;

	/** Damage per TurnEnd tick while status is active (e.g. poison DoT). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TickDamage = 5.0f;

	/** Maximum radius (cm) of the status application; 0 = unlimited (global). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Radius = 300.0f;

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};