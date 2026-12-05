#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WormGameMode.generated.h"

class UWormSchemeAsset;

UCLASS()
class WORMSCORE_API AWormGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWormGameMode();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scheme")
	TObjectPtr<UWormSchemeAsset> ActiveScheme;

	UPROPERTY(BlueprintReadOnly, Category = "Wind")
	FVector WindVelocity = FVector::ZeroVector;

	void PossessNextWorm();

private:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> TeamQueue;

	int32 CurrentTeamIndex = 0;
	int32 CurrentWormIndex = 0;
};