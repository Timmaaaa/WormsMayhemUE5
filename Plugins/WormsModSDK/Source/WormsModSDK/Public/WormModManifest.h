#pragma once

#include "CoreMinimal.h"
#include "WormModManifest.generated.h"

USTRUCT(BlueprintType)
struct WORMSMODSDK_API FWormModManifest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ModId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Version;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Author;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 LoadOrder = 0;
};