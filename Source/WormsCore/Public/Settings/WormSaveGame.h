#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WormSaveGame.generated.h"

/** P5.2: Aktuelle SaveGame-Version. Erhöhen bei strukturellen Änderungen. */
#define WORMSAVEGAME_CURRENT_VERSION 2

/** P1.3: Persistente Einstellungen (Grafik-Presets, Audio-Mixer, Steuerung & Gameplay). */
UCLASS()
class WORMSCORE_API UWormSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UWormSaveGame();

	/** SaveGame-Format-Version (für Migration alter Saves). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Versioning")
	int32 SaveGameVersion = WORMSAVEGAME_CURRENT_VERSION;

	/** Grafik-Preset-Index: 0=Low, 1=Medium, 2=High, 3=8GB-VRAM-Safe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Graphics")
	int32 GraphicsPresetIndex = 1;

	/** Voxel-Chunk-Sichtweite in Chunks (Preset-abhaengig, User-Override). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Graphics", meta = (ClampMin = "1", ClampMax = "16"))
	int32 VoxelViewDistanceChunks = 6;

	/** Audio-Mixer: Master (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float MasterVolume = 1.0f;

	/** Audio-Mixer: SFX (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float SfxVolume = 1.0f;

	/** Audio-Mixer: Musik (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float MusicVolume = 1.0f;

	/** Audio-Mixer: Wurm-Voicebanks (0..1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Audio", meta = (ClampMin = "0", ClampMax = "1"))
	float VoicebankVolume = 1.0f;

	/** Maus-Empfindlichkeit (0.1..5). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Gameplay", meta = (ClampMin = "0.1", ClampMax = "5"))
	float CameraSensitivity = 1.0f;

	/** Y-Achse invertieren. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Gameplay")
	bool bInvertYAxis = false;

	// --- P1.5: Stream-Modus ---

	/** Stream-Modus aktiv: maskiert Pfade/Systemnamen, DMCA-safe Audio, Clean-HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Streaming")
	bool bStreamerMode = false;

	/** HUD-Elemente aus Webcam-Ecken (unten links/rechts) verschieben. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings|Streaming")
	bool bCleanHUD = false;

	// --- P4.2e: Meta-Progression Persistence ---

	/** XP (Meta-Progression). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 SavedXP = 0;

	/** Währung (Scrap / Gold-Nuts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 SavedCurrency = 0;

	/** Freigeschaltete Perks (IDs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TArray<FString> SavedUnlockedPerkIds;

	/** Freigeschaltete Cosmetics (IDs). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TArray<FString> SavedUnlockedCosmeticIds;

	/** Freigeschaltete Waffen (IDs; P3.1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TArray<FString> SavedUnlockedWeaponIds;

	// --- P4.2e: OpenWorld World State ---

	/** Eroberte Forts (World-State, Fast-Travel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|OpenWorld")
	TArray<FString> SavedCapturedFortNames;

	/** Freigeschaltete Boss-Blueprints (Armory). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|OpenWorld")
	TArray<FString> SavedUnlockedBossBlueprintIds;
};