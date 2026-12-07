#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WormModManagerSubsystem.generated.h"

class UAssetManager;
class UWormWeaponDefinition;
class UWormPayloadRegistry;
class UWormSchemeAsset;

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

	/** Get a scheme loaded from a mod manifest (by schemeId). */
	UWormSchemeAsset* GetScheme(const FString& SchemeId) const;

	/** Get all schemes loaded from mod manifests. */
	TArray<UWormSchemeAsset*> GetAllSchemes() const;

	/** Apply a payload override (flat key-value JSON object) onto an FInstancedStruct.
	 *  Unknown keys are skipped. Returns true if at least one property was overridden. */
	bool ApplyPayloadOverride(const TSharedPtr<class FJsonObject>& OverrideObj, FInstancedStruct& Payload) const;

private:
	void ScanAndLoadMods();
	void MountPakFiles(const FString& ModPath);
	void ParseWeaponManifest(const TSharedPtr<class FJsonObject>& WeaponObj);
	void ParseSchemeManifest(const TSharedPtr<class FJsonObject>& SchemeObj);
	void ApplyPayloadOverrides(const TSharedPtr<class FJsonObject>& OverrideObj, UWormWeaponDefinition* Definition);

	UPROPERTY()
	TObjectPtr<UAssetManager> AssetManager;

	UPROPERTY()
	TObjectPtr<UWormPayloadRegistry> PayloadRegistry;

	TMap<FString, UWormWeaponDefinition*> WeaponDefinitions;
	TMap<FString, TArray<UWormWeaponDefinition*>> ModWeapons;
	TMap<FString, UWormSchemeAsset*> SchemeAssets;
};