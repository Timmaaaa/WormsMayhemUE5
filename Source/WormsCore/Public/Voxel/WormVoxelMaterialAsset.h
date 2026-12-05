#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WormVoxelMaterialAsset.generated.h"

/**
 * Definiert ein Material innerhalb des Voxel-Terrains.
 * Wird pro Chunk-Zelle per MaterialId referenziert.
 */
UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormVoxelMaterialAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Eindeutige ID, Referenz im Voxel-Feld (0 = leer/Luft). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (ClampMin = "1", UIMin = "1"))
	int32 MaterialId = 1;

	/** Wie stark Explosionen dieses Material entfernen (0 = unzerstörbar, 1 = normal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float BlastResistance = 0.5f;

	/** Physikalische Sprungkraft der Oberfläche (0 = kein Bounce, 1 = perfect). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0"))
	float Restitution = 0.2f;

	/** Darf das Ninja-Seil an diesem Material befestigt werden? */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel")
	bool bAllowRopeAttach = true;

	/** Basis-Farbe der Oberfläche (Marching-Cubes Vertex-Farbquelle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel")
	FColor SurfaceColor = FColor(110, 110, 90);

	/** Für Asset-Registry-Referenzen: gibt MaterialId zurück. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("WormVoxelMaterial"), GetFName());
	}
};