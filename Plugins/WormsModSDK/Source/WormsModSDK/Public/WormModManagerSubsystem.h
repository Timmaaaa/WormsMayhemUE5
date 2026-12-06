#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WormModManagerSubsystem.generated.h"

class UAssetManager;
class UWormWeaponDefinition;

UCLASS()
class WORMSMODSDK_API UWormModManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Load all mods from the Mods/ directory. */
	void LoadMods();

	/** Get a weapon definition by its ID (from mod manifest). */
	UWormWeaponDefinition* GetWeaponDefinition(const FString& WeaponId) const;

	/** Get all loaded weapon definitions. */
	TArray<UWormWeaponDefinition*> GetAllWeaponDefinitions() const;

private:
	void ScanAndLoadMods();
	void MountPakFiles(const FString& ModPath);
	void ParseWeaponManifest(const TSharedPtr<class FJsonObject>& WeaponObj);

	UPROPERTY()
	TObjectPtr<UAssetManager> AssetManager;

	TMap<FString, UWormWeaponDefinition*> WeaponDefinitions;
	TMap<FString, TArray<UWormWeaponDefinition*>> ModWeapons;
};