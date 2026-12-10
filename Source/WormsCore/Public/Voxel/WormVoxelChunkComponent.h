#pragma once

#include "CoreMinimal.h"
#include "Components/DynamicMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "WormVoxelChunkComponent.generated.h"

class UWormVoxelWorld;
class UMaterialInterface;

/** Konstanten des Voxel-Rasters. */
namespace WormsVoxel
{
	/** Kantenlänge eines Chunks in Voxeln (16x16x16). */
	constexpr int32 ChunkSize = 16;
	/** Kantenlänge eines Voxel in cm. */
	constexpr float VoxelSize = 25.0f;
	/** SDF-Schwelle: unterhalb = fest. */
	constexpr float DensitySolidThreshold = 0.0f;
}

/**
 * Ein 16x16x16 Voxel-Chunk.
 * Hält ein SDF-Density-Feld (Float) und die zugehörigen Material-IDs pro Zelle,
 * baut das Mesh asynchron über FWormChunkMesherTask (Surface Nets) und
 * stellt Kollision über UDynamicMeshComponent bereit.
 */
UCLASS(ClassGroup = (Worms), meta = (BlueprintSpawnableComponent))
class WORMSCORE_API UWormVoxelChunkComponent : public UDynamicMeshComponent
{
	GENERATED_BODY()

public:
	UWormVoxelChunkComponent();

	/** Chunk-Index im Spatial-Hash der Welt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	FIntVector ChunkIndex = FIntVector::ZeroValue;

	/** Referenz auf die besitzende Voxel-Welt (wird vom Actor gesetzt). */
	UPROPERTY(Transient)
	TObjectPtr<AActor> OwningWorldActor = nullptr;

	/** Setzt die SDF-Dichte einer Zelle (lokal 0..15). */
	void SetVoxelDensity(int32 LocalX, int32 LocalY, int32 LocalZ, float Density, int32 MaterialId);

	/** Liefert die SDF-Dichte; false wenn lokal außerhalb. */
	bool GetVoxelDensity(int32 LocalX, int32 LocalY, int32 LocalZ, float& OutDensity, int32& OutMaterialId) const;

	/** Wendet eine kugelförmige Krater-Verformung im Weltraum auf den Chunk an. */
	void ApplyCrater(const FVector& WorldCenter, float WorldRadius, float FalloffSharpness,
		const TMap<int32, float>& MaterialResistanceLookup);

	/** Markiert den Chunk als dirty und stößt einen asynchronen Rebuild an. */
	void MarkChunkDirty();

	/** Startet (oder plant) den asynchronen Meshing-Task. */
	void TriggerAsyncRebuild();

	/** Rebuild sofort auf dem GameThread (z.B. für Editor/Dedicated-Test). */
	void RebuildMeshSync();

	/** Wird vom Mesher-Task auf dem GameThread nach Apply aufgerufen. */
	void FinishAsyncRebuild();

	/** True, wenn noch ein Task läuft oder der Chunk dirty ist. */
	bool IsPendingRebuild() const { return bPendingRebuild || bBuildInProgress; }

	/** Wandelt lokale Voxelkoordinaten (0..ChunkSize-1) in Weltkoordinaten um. */
	UFUNCTION(BlueprintPure, Category = "Voxel")
	FVector LocalVoxelToWorld(int32 LocalX, int32 LocalY, int32 LocalZ) const;

	/** Wandelt Weltkoordinaten in lokale Voxelkoordinaten um; false wenn außerhalb des Chunks. */
	bool WorldToLocalVoxel(const FVector& WorldPos, int32& OutX, int32& OutY, int32& OutZ) const;

	/** Chunks-Weltursprung (untere, hintere, linke Ecke). */
	FVector GetChunkOrigin() const;

	/** Füllt das SDF-Feld mit Nullen und cached den Chunk-Origin (vor jedem Sampling aufrufen). */
	void InitEmptyField();

	/** Füllt den Chunk initial mit Dichte- (und optional Material-) Funktion. */
	void InitializeFromDensityFunction(const TFunctionRef<float(const FVector&)>& DensityFunc,
		const TFunctionRef<int32(const FVector&)>* MaterialFunc = nullptr);

	/** Direktzugriff auf das SDF-Feld (für den Mesher-Task). */
	const TArray<float>& GetDensityField() const { return DensityField; }
	const TArray<int32>& GetMaterialIdField() const { return MaterialIdField; }

	/** Kopiert DensityField und MaterialIdField aus einem anderen Chunk (z.B. Preview -> Editable Bake). */
	void CopyVoxelFieldsFrom(const UWormVoxelChunkComponent& Source);

	/** Fügt Voxel-Terrain kugelförmig hinzu (Editor-Sculpting-Pinsel). */
	void ApplyAdditiveBrush(const FVector& WorldCenter, float WorldRadius, int32 MaterialId);

	// --- P4.1: Sculpting-Pinsel-Varianten (Kugel, Würfel, Zylinder) + Glätten ---

	/** Würfel-Pinsel: additiv/subtraktiv im achsparallelen Quader. */
	void ApplyBrushBox(const FVector& WorldCenter, float HalfExtent, bool bAdd, int32 MaterialId);

	/** Zylinder-Pinsel: additiv/subtraktiv entlang der Z-Achse. */
	void ApplyBrushCylinder(const FVector& WorldCenter, float Radius, float HalfHeight, bool bAdd, int32 MaterialId);

	/** Glätt-Pinsel: mittelt Dichte nachbarschaftlicher Solids (weiche Kanten). */
	void ApplySmoothBrush(const FVector& WorldCenter, float Radius);

	/** Weltursprung des Chunks in Weltkoordinaten. */
	FVector GetChunkWorldOrigin() const { return CachedChunkOrigin; }

public:
	/** Index-Helfer: (x, y, z) -> flacher Index. */
	static int32 FieldIndex(int32 X, int32 Y, int32 Z)
	{
		return (Z * WormsVoxel::ChunkSize * WormsVoxel::ChunkSize)
			+ (Y * WormsVoxel::ChunkSize)
			+ X;
	}

	/** SDF-Dichtfeld, flach, Größe ChunkSize^3. */
	UPROPERTY(Transient)
	TArray<float> DensityField;

	/** Material-IDs pro Zelle, flach, Größe ChunkSize^3. */
	UPROPERTY(Transient)
	TArray<int32> MaterialIdField;

	/** Cached Chunk-Origin (Component-Relativposition + Welt-Offset). */
	FVector CachedChunkOrigin = FVector::ZeroVector;

	/** VertexColor-Material (M_VoxelTerrain) — zugewiesen in InitializeFromDensityFunction. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> VertexColorMaterial;

	bool bPendingRebuild = false;
	bool bBuildInProgress = false;
	bool bDirtyDuringBuild = false;
};