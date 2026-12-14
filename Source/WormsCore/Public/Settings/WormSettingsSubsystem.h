#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Settings/WormSaveGame.h"
#include "WormSettingsSubsystem.generated.h"

class AWormCharacter;

/** P1.3: Laedt/Speichert Einstellungen persistent, wendet Presets auf UGameUserSettings an
 *  und stellt Audio-/Gameplay-Werte fuer HUD & Character bereit. */
UCLASS()
class WORMSCORE_API UWormSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Laedt UWormSettings aus Slot oder erzeugt Defaults. Wendet Presets + Volumes an. */
	void LoadSettings();

	/** Speichert aktuelle Settings in den Slot. */
	void SaveSettings();

	/** Current save game (always non-null after LoadSettings). */
	UWormSaveGame* GetSaveGame() const { return CachedSettings; }

	/** Wendet ein Grafik-Preset auf UGameUserSettings an (ShadowQuality, ViewDistanceScale, Voxel-Sichtweite). */
	void ApplyGraphicsPreset(int32 PresetIndex);

	/** Setzt Master/SFX/Musik/Voicebank-Volume (0..1) und wendet sie auf SoundClass-Overlays an. */
	void SetAudioVolumes(float InMaster, float InSfx, float InMusic, float InVoicebank);

	/** Kamera-Empfindlichkeit + Invert-Y (wird von AWormCharacter::HandleLook gelesen). */
	void SetGameplayInput(float InSensitivity, bool bInInvertY);

	/** Character registriert sich bei Possession; bekommt Sensitivitaets-Updates. */
	void RegisterCharacter(AWormCharacter* Worm);
	void UnregisterCharacter(AWormCharacter* Worm);

	float GetCameraSensitivity() const { return CachedSettings ? CachedSettings->CameraSensitivity : 1.0f; }
	bool GetInvertY() const { return CachedSettings ? CachedSettings->bInvertYAxis : false; }

	// --- P1.5: Stream-Modus ---

	/** Stream-Modus ein/aus; wendet Masking + Audio-Filter + HUD-Optionen an. */
	void SetStreamerMode(bool bEnabled);
	bool IsStreamerModeEnabled() const { return CachedSettings ? CachedSettings->bStreamerMode : false; }
	bool IsCleanHUDEnabled() const { return CachedSettings ? CachedSettings->bCleanHUD : false; }

	/** Maskiert lokale Dateipfade/Systemnamen fuer UI/Overlays/Bug-Reports. */
	FString SanitizeForStream(const FString& Input) const;

	/** Liest Mods/StreamNames.json fuer Viewer-Namen (dynamische Namensliste). */
	TArray<FString> GetStreamViewerNames() const;

	/** Voxel-Chunk-Sichtweite (aus Preset + User-Override). */
	int32 GetVoxelViewDistanceChunks() const { return CachedSettings ? CachedSettings->VoxelViewDistanceChunks : 6; }

	/** Save-Slot-Name. */
	static FString GetSlotName() { return TEXT("WormsMayhemSettings"); }
	static int32 GetSlotVersion() { return 2; }

	/** P5.2: Migriert altes SaveGame auf aktuelle Version (abwärtskompatibel). */
	static void MigrateSaveGame(TObjectPtr<UWormSaveGame>& SaveGame);

private:
	UPROPERTY()
	TObjectPtr<UWormSaveGame> CachedSettings;

	/** Registrierte Würmer (Sensitivitäts-Propagation). */
	TArray<TWeakObjectPtr<AWormCharacter>> RegisteredCharacters;

	/** Wendet die in CachedSettings gespeicherten Werte auf Engine/Audio an. */
	void ApplyAll();

	/** Propagiert Sensitivitaet/InvertY an alle registrierten Character. */
	void PushGameplayInputToCharacters();
};