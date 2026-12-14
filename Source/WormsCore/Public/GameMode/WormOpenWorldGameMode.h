#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WormOpenWorldGameMode.generated.h"

class AWormCharacter;
class AWormVoxelWorld;
class UWormProgressionSubsystem;
class AWormFort;

/**
 * P4.2a: OpenWorld-GameMode für die große Overworld-Oberwelt.
 * 
 * Merkmale:
 * - Große prozedurale Inselwelt (Archipel) mit Chunk-Streaming
 * - Freie Bewegung ohne Runden-Timer
 * - Squad-Verwaltung (mehrere Würmer, alle spielbar)
 * - Integration mit UWormProgressionSubsystem für Fortschritt
 */
UCLASS()
class WORMSCORE_API AWormOpenWorldGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWormOpenWorldGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Overworld-Voxel-Welt (großes Chunk-Raster). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "OpenWorld")
	TObjectPtr<AWormVoxelWorld> OpenWorldVoxelWorld;

	/** Seed für die prozedurale Generierung. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenWorld|Generator")
	int32 WorldSeed = 42;

	/** Anzahl Chunks in X/Y (Z-Grid wird automatisch berechnet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenWorld|Generator", meta = (ClampMin = "2", ClampMax = "32"))
	FIntVector ChunkGridDimensions = FIntVector(16, 16, 8);

	/** Inselradius in cm (pro Insel). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenWorld|Generator", meta = (ClampMin = "500", ClampMax = "5000"))
	float IslandRadius = 2000.0f;

	/** Anzahl Inseln im Archipel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "OpenWorld|Generator", meta = (ClampMin = "1", ClampMax = "20"))
	int32 IslandCount = 5;

	/** Squad: alle aktiven Würmer. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Squad")
	TArray<TObjectPtr<AWormCharacter>> SquadWorms;

	/** Index des aktuell aktiven Wurms im Squad. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Squad")
	int32 ActiveWormIndex = 0;

	/** Progression-Subsystem (GameInstance-Subsystem). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Progression")
	TObjectPtr<UWormProgressionSubsystem> ProgressionSubsystem;

	/** Wind-Velocity (für Ballistik). */
	UPROPERTY(BlueprintReadOnly, Category = "Wind")
	FVector WindVelocity = FVector::ZeroVector;

	/** Liste aller gespawnten Forts (P4.2b). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Forts")
	TArray<TObjectPtr<AWormFort>> SpawnedForts;

	/** P4.2d: Schnellreise-Punkte (eroberte Forts). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "FastTravel")
	TArray<TObjectPtr<AWormFort>> UnlockedFastTravelPoints;

	/** P4.2d: Gebiete/Brücken freigeschaltet (alle Forts erobert). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "WorldState")
	bool bAreasUnlocked = false;

	/** Wechselt zum nächsten Wurm im Squad. */
	UFUNCTION(BlueprintCallable, Category = "OpenWorld|Squad")
	void CycleToNextWorm();

	/** Possessiert den aktiven Wurm. */
	void PossessActiveWorm();

	/** Spawned die Squad-Würmer an Startpositionen. */
	void SpawnSquadWorms();

	/** Generiert die OpenWorld-Voxel-Welt. */
	void GenerateOpenWorld();

	/** P4.2d: Schnellreise zu einem eroberten Fort. */
	UFUNCTION(BlueprintCallable, Category = "OpenWorld|FastTravel")
	bool FastTravelToFort(AWormFort* TargetFort);

	/** P4.2d: Prüft ob Fort Schnellreise-Punkt ist. */
	UFUNCTION(BlueprintPure, Category = "OpenWorld|FastTravel")
	bool IsFortFastTravelPoint(AWormFort* Fort) const;

	/** P4.2d: Spawned Brücken wenn alle Forts erobert wurden. */
	void SpawnUnlockableBridges();

	/** P4.2d: Prüft Weltzustand (eroberte Forts, Schnellreise-Punkte, Gebiete). */
	void CheckWorldState();

protected:
	/** Initialisiert die Lighting-Fallbacks (DirectionalLight, SkyLight, SkyAtmosphere). */
	void SpawnLightingFallback();

public:
	/** Spawned die Overworld-Voxel-Welt. */
	void SpawnVoxelWorld();

	/** Spawned gegnerische Forts (P4.2b). */
	void SpawnForts();
};