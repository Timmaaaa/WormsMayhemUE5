#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WormVoicebank.h"
#include "WormModManifest.h"
#include "WormModManagerSubsystem.generated.h"

class UAssetManager;
class UWormWeaponDefinition;
class UWormPayloadRegistry;
class UWormSchemeAsset;
class FPakPlatformFile;

UCLASS()
class WORMSMODSDK_API UWormModManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Load all mods from the Mods/ directory. */
	void LoadMods();

	/** Get all recognized mod manifests (P1.2 Mod-Manager). */
	TArray<FWormModManifest> GetAllManifests() const;

	/** Get a specific mod manifest by ModId. */
	const FWormModManifest* GetManifest(const FString& ModId) const;

	/** Set mod enabled state (P1.2 Mod-Manager checkbox). */
	void SetModEnabled(const FString& ModId, bool bEnabled);

	/** Check if a mod is enabled (default: true). */
	bool IsModEnabled(const FString& ModId) const;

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

	// --- Paket E: Community-Voicebanks ---

	/** Voicebank-Manifest per ID (voicebanks[] in mod.json). nullptr wenn unbekannt. */
	const FWormVoicebankManifest* GetVoicebank(const FString& VoicebankId) const;

	/** Alle registrierten Voicebank-IDs. */
	TArray<FString> GetAllVoicebankIds() const;

	/**
	 * Spielt den Sound-Slot eines Voicebank-Events. Fehlende/korrupte Dateien oder
	 * Events fuehren nur zu einem Warning-Log (graceful Fallback, kein Crash).
	 * Returns true wenn ein Sound abgespielt wurde.
	 */
	bool PlayVoiceEvent(const FString& VoicebankId, const FString& EventTag,
		UObject* WorldContext, const FVector& Location) const;

	/** Lädt eine WAV-Datei als USoundWave (PCM, 8/16/24/32-bit). nullptr bei Fehler. */
	static USoundWave* LoadSoundWaveFromWavFile(const FString& FilePath, const FString& SoundName);

	// --- P5.1B: Mod-Checksum-Abgleich & Auto-Sync ---

	/** Berechnet SHA256-Hash aller Dateien in einem Mod-Verzeichnis (rekursiv, sortiert). */
	static FString ComputeModContentHash(const FString& ModDir);

	/** Vergleicht lokale Mod-Checksummen mit einer Server-Liste.
	 *  Returns array of mismatched ModIds (empty = all match). */
	TArray<FString> CheckModChecksums(const TMap<FString, FString>& ServerModHashes) const;

	/** Gibt lokale Checksummen zurück (ModId → SHA256-Hash). */
	TMap<FString, FString> GetLocalModChecksums() const { return LocalModChecksums; }

private:
	void ScanAndLoadMods();
	void MountPakFiles();
	/** Entfernt alle gemounteten Pak-Dateien wieder aus dem PlatformFileManager (Crash-Fix: Shutdown-Assertion). */
	void UnmountPakFiles();
	void ParseWeaponManifest(const TSharedPtr<class FJsonObject>& WeaponObj);
	void ParseSchemeManifest(const TSharedPtr<class FJsonObject>& SchemeObj);
	void ParseVoicebankManifest(const TSharedPtr<class FJsonObject>& VoicebankObj, const FString& ModDir, const FString& ModId);
	void ApplyPayloadOverrides(const TSharedPtr<class FJsonObject>& OverrideObj, UWormWeaponDefinition* Definition);

	UPROPERTY()
	TObjectPtr<UAssetManager> AssetManager;

	UPROPERTY()
	TObjectPtr<UWormPayloadRegistry> PayloadRegistry;

	/** Geladene Mod-Manifests (P1.2 Mod-Manager); Keys = ModId. */
	UPROPERTY()
	TMap<FString, FWormModManifest> ModManifests;

	/** Mod-enabled state (P1.2 Mod-Manager checkbox); Keys = ModId. */
	UPROPERTY()
	TMap<FString, bool> ModEnabledState;

	TMap<FString, UWormWeaponDefinition*> WeaponDefinitions;
	TMap<FString, TArray<UWormWeaponDefinition*>> ModWeapons;
	TMap<FString, UWormSchemeAsset*> SchemeAssets;

	/** Geladene Voicebanks (Paket E); Keys = VoicebankId. */
	UPROPERTY()
	TMap<FString, FWormVoicebankManifest> VoicebankManifests;

	/** Gemountete Pak-Dateien; muessen vor Shutdown wieder entfernt werden. */
	TArray<FPakPlatformFile*> MountedPakFiles;

	/** P5.1B: Lokale Mod-Checksummen (ModId → SHA256-Hash) fuer Lobby-Sync. */
	UPROPERTY()
	TMap<FString, FString> LocalModChecksums;
};