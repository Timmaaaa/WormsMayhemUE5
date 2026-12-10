#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Voxel/WormIslandGenerator.h"
#include "WormMapEditorMode.generated.h"

class AWormVoxelWorld;
class ACameraActor;
class UWormMapEditorWidget;

/** Biome/Theme-Auswahl für den prozeduralen Map-Generator. */
UENUM(BlueprintType)
enum class EWormMapBiome : uint8
{
	ClassicAtoll UMETA(DisplayName = "Classic Atoll"),
	SunbleachedAtoll UMETA(DisplayName = "Sunbleached Atoll"),
	IroncladFoundry UMETA(DisplayName = "Ironclad Foundry"),
	ObsidianCaldera UMETA(DisplayName = "Obsidian Caldera")
};

/** Konfigurierbare Parameter des Random-Map-Generators im Map-Creator. */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormMapGeneratorSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator")
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator")
	EWormMapBiome Biome = EWormMapBiome::ClassicAtoll;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator", meta = (ClampMin = "0.5", ClampMax = "2.5"))
	float IslandScale = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CavernDensity = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator", meta = (ClampMin = "0", ClampMax = "4"))
	int32 BridgeCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator")
	bool bMirrorSymmetry = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Generator")
	bool bPreviewSpawnsAndBarrels = true;

	/** Wandelt die Editor-Einstellungen in deterministische FWormIslandParams um. */
	WormsIsland::FWormIslandParams ToIslandParams() const;
};

/** Vorschau-Marker für automatisch platzierte Team-Spawns & explosive Fässer. */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormMapSpawnPreview
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Preview")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Preview")
	bool bIsBarrel = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|Preview")
	int32 TeamIndex = 0;
};

/**
 * In-Game Map-Creator GameMode mit Random-Map-Generator, Live-Preview und Bake in editierbare Chunks.
 */
UCLASS()
class WORMSCORE_API AWormMapEditorMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWormMapEditorMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Initialisiert Preview- & Editable-VoxelWorld, Preview-Kamera und Editor-UI. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	void InitializeEditorWorld();

	/** Generiert einen neuen Zufalls-Seed via FMath::Rand() und aktualisiert sofort die Live-Vorschau. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	int32 RandomizeMap();

	/** Übernimmt neue Generator-Einstellungen und regeneriert die Live-Vorschau. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	void SetGeneratorSettings(const FWormMapGeneratorSettings& NewSettings);

	/** Baut die Live-Vorschau-Insel, Spawn/Barrel-Marker und rahmt die Kamera neu ein. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	void RegeneratePreview();

	/** "Generate & Edit": Überträgt die Preview-Insel in die aktive editierbare VoxelWorld. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	bool BakePreviewToEditableWorld();

	/** Sculptet auf der gebackenen editierbaren VoxelWorld (Abtragen via Krater oder Hinzufügen). */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	bool SculptAtWorldPos(const FVector& WorldPos, float Radius, bool bAddTerrain, int32 MaterialId = 2);

	/** Speichert die aktuelle editierbare Map unter Saved/CustomMaps/<MapName>.wmap. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	bool SaveCustomMap(const FString& MapName, FString& OutFilePath) const;

	/** Exportiert die aktuelle Map als fertiges Mod-Paket nach Mods/<MapName>/ (inkl. mod.json + .wmap). */
	UFUNCTION(BlueprintCallable, Category = "MapEditor")
	bool ExportToMod(const FString& MapName, FString& OutModDir) const;

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	AWormVoxelWorld* GetPreviewVoxelWorld() const { return PreviewVoxelWorld.Get(); }

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	AWormVoxelWorld* GetEditableVoxelWorld() const { return EditableVoxelWorld.Get(); }

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	UWormMapEditorWidget* GetEditorWidget() const { return EditorWidget.Get(); }

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	const FWormMapGeneratorSettings& GetGeneratorSettings() const { return GeneratorSettings; }

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	const TArray<FWormMapSpawnPreview>& GetPreviewMarkers() const { return PreviewMarkers; }

	UFUNCTION(BlueprintPure, Category = "MapEditor")
	bool IsPreviewBaked() const { return bPreviewBaked; }

	/** Chunk-Grid-Größe (z.B. in Tests auf 2x2x2 reduzierbar für schnelle Headless-Läufe). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor")
	FIntVector EditorChunkGridDimensions = FIntVector(6, 6, 4);

	/** Optionale Widget-Klasse; Fallback ist UWormMapEditorWidget::StaticClass(). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor|UI")
	TSubclassOf<UWormMapEditorWidget> EditorWidgetClass;

protected:
	void UpdatePreviewCamera(float DeltaSeconds);
	void BuildSpawnAndBarrelPreviews(const WormsIsland::FWormIslandParams& Params);
	bool SerializeMapJson(const FString& MapName, FString& OutJson) const;

	UPROPERTY(Transient)
	TObjectPtr<AWormVoxelWorld> PreviewVoxelWorld;

	UPROPERTY(Transient)
	TObjectPtr<AWormVoxelWorld> EditableVoxelWorld;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> PreviewCameraActor;

	UPROPERTY(Transient)
	TObjectPtr<UWormMapEditorWidget> EditorWidget;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MapEditor")
	FWormMapGeneratorSettings GeneratorSettings;

	UPROPERTY(Transient)
	TArray<FWormMapSpawnPreview> PreviewMarkers;

	bool bPreviewBaked = false;
	float PreviewOrbitAngle = 0.0f;
	float PreviewOrbitRadius = 2200.0f;
	float PreviewCameraHeight = 900.0f;
};
