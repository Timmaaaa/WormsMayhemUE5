#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Voxel/WormVoxelChunkComponent.h"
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

	/** Liefert den Chunk an der angegebenen Weltposition (oder nullptr). */
	UWormVoxelChunkComponent* GetChunkAtWorldPos(const FVector& WorldPos) const;

	/** Liefert den Chunk am angegebenen Index (oder nullptr). */
	UWormVoxelChunkComponent* GetChunkAtIndex(const FIntVector& ChunkIndex) const;

	/** Stößt Rebuild für alle dirty Chunks an. */
	void ProcessPendingRebuilds();

protected:
	virtual void BeginPlay() override;

private:
	/** Spatial-Hash: Chunk-Index -> Chunk-Component. */
	UPROPERTY(Transient)
	TMap<FIntVector, TObjectPtr<UWormVoxelChunkComponent>> ChunkSpatialHash;

	/** Chunk-Kantenlänge (16). */
	static constexpr int32 ChunkSize = WormsVoxel::ChunkSize;

	/** Voxel-Kantenlänge in cm (25). */
	static constexpr float VoxelSize = WormsVoxel::VoxelSize;

	/** Wandelt Weltkoordinaten in Chunk-Index um. */
	FIntVector WorldPosToChunkIndex(const FVector& WorldPos) const;

	/** Chunks-Weltursprung (untere, hintere, linke Ecke). */
	FVector GetChunkWorldOrigin(const FIntVector& ChunkIndex) const;
};