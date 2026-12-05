#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WormModManagerSubsystem.generated.h"

class UAssetManager;

UCLASS()
class WORMSMODSDK_API UWormModManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void ScanAndLoadMods();
	void MountPakFiles(const FString& ModPath);

	UPROPERTY()
	TObjectPtr<UAssetManager> AssetManager;
};