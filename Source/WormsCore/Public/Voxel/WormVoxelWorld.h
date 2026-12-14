#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormVoxelMaterialAsset.h"
#include "WormVoxelWorld.generated.h"

class UWormVoxelChunkComponent;

/**
 * Verwaltet die Voxel-Welt über einen Spatial-Hash.
 * Stellt Chunk-Generierung, Zerstörung (Krater) und asynchrone Meshing-Verwaltung bereit.
 */
UCLASS()
class WORMSCORE_API AWormVoxelWorld : public AActor
{
	GENERATED_BODY()

public:
	AWormVoxelWorld();

	/** Anzahl Chunks des Rasters in X/Y/Z; das Raster ist um den Actor zentriert. */
	UPROPERTY(EditAnywhere, Category = "Voxel")
	FIntVector ChunkGridDimensions = FIntVector(8, 8, 6);

	/** Initialisiert die Welt mit einer Dichte-Funktion (pro Chunk). */
	void InitializeWorld(const TFunctionRef<void(const FIntVector&, UWormVoxelChunkComponent&)>& ChunkInitializer);

	/** Wendet einen kugelförmigen Krater im Weltraum an und markiert betroffene Chunks als dirty. */
	void ApplySphericalCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness,
		const TMap<int32, float>& MaterialResistanceLookup);

	/** Prüft, ob noch Meshing-Tasks ausstehen. */
	bool HasPendingChunkRebuilds() const;

	/** True, wenn alle Chunks fertig gemesht sind. */
	bool IsSimulationSettled() const { return !HasPendingChunkRebuilds(); }

	/** Liefert den Chunk an der angegebenen Weltposition (oder nullptr). */
	UWormVoxelChunkComponent* GetChunkAtWorldPos(const FVector& WorldPos) const;

	/** Liefert den Chunk am angegebenen Index (oder nullptr). */
	UWormVoxelChunkComponent* GetChunkAtIndex(const FIntVector& ChunkIndex) const;

	/** Alle Chunks im Spatial-Hash (z.B. für Editor-Bake & Serialisierung). */
	const TMap<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>& GetChunkSpatialHash() const { return ChunkSpatialHash; }

	/** Stößt Rebuild für alle dirty Chunks an. */
	void ProcessPendingRebuilds();

	/** Material-Registry: MaterialId -> Material-Asset (für BlastResistance, bAllowRopeAttach, SurfaceColor). */
	void RegisterVoxelMaterial(UWormVoxelMaterialAsset* Asset);

	/** Liefert Material-Asset für MaterialId (oder nullptr, wenn nicht registriert). */
	UWormVoxelMaterialAsset* GetMaterialAsset(int32 MaterialId) const;

	/** Liefert BlastResistance für MaterialId (Builtin-Defaults: 1=0.2, 2=0.5, 3=0.8, 5=0.3, 6=0.6, 7=0.1, 9=0.15). */
	float GetMaterialBlastResistance(int32 MaterialId) const;

	/** Liefert bAllowRopeAttach für MaterialId (Builtin-Defaults: alle true außer 6=Steel=false, 7=Barrel=false, 9=Obsidian=false). */
	bool GetMaterialRopeAttach(int32 MaterialId) const;

	// --- P5.1A: Voxel-Synchronisation (Late-Join + Delta) ---

public:
	/** Insel-Seed (repliziert für deterministische Terrain-Rekonstruktion auf Clients). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Network")
	int32 IslandSeed = 1337;

	/** Krater-Log: Weltpositionen aller angewendeten Krater (für Delta-Sync + Late-Join). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Voxel|Network")
	TArray<FVector> CraterCenters;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Voxel|Network")
	TArray<float> CraterRadii;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Voxel|Network")
	TArray<float> CraterFalloffSharpness;

	/** Registriert + wendet Krater an (server-only; repliziert via GameState). */
	void RecordCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness);

	/** Wendet replizierten Krater auf Voxel-Welt an (Client-seitig, deterministisch). */
	void ApplyCraterFromSync(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness);

protected:
	virtual void BeginPlay() override;

private:
	/** Spatial-Hash: Chunk-Index -> Chunk-Component. */
	UPROPERTY(Transient)
	TMap<FIntVector, TObjectPtr<UWormVoxelChunkComponent>> ChunkSpatialHash;

	/** Material-Registry: MaterialId -> Asset. */
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UWormVoxelMaterialAsset>> MaterialRegistry;

	/** Chunk-Kantenlänge (16). */
	static constexpr int32 ChunkSize = WormsVoxel::ChunkSize;

	/** Voxel-Kantenlänge in cm (25). */
	static constexpr float VoxelSize = WormsVoxel::VoxelSize;

	/** Wandelt Weltkoordinaten in Chunk-Index um. */
	FIntVector WorldPosToChunkIndex(const FVector& WorldPos) const;

	/** Chunks-Weltursprung (untere, hintere, linke Ecke). */
	FVector GetChunkWorldOrigin(const FIntVector& ChunkIndex) const;
};