#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "WormGameInstance.generated.h"

class UWormSchemeAsset;

/**
 * P1.4: GameInstance für Skirmish-Parameter-Übergabe von MainMenu zu GameMode.
 */
UCLASS()
class WORMSCORE_API UWormGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Skirmish-Parameter (von MainMenu gesetzt, von GameMode gelesen). */
	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	int32 SkirmishTeamCount = 2;

	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	int32 SkirmishWormsPerTeam = 3;

	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	FString SkirmishLevelMap;

	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	TObjectPtr<UWormSchemeAsset> SkirmishScheme;

	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	bool Skirmish2DMode = false;

	UPROPERTY(BlueprintReadWrite, Category = "Skirmish")
	bool SkirmishRealtimeMode = false;
};