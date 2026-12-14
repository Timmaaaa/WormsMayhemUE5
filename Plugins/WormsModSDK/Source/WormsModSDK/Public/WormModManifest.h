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

	/** SHA256-Hash of the mod's content files (computed at load time for checksum validation). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ContentHash;

	/** Version string from the mod.json for network sync validation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString NetworkVersion;
};