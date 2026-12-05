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

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};

USTRUCT(BlueprintType)
struct WORMSCORE_API FWormKnockbackPayload : public FWormPayloadEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float KnockbackForce = 800.0f;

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

	virtual void Execute(const FVector& ImpactPoint, AActor* Instigator) const override;
};