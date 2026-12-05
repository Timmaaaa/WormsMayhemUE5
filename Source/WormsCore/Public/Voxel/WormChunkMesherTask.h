#pragma once

#include "CoreMinimal.h"
#include "Async/AsyncWork.h"
#include "Templates/UniquePtr.h"
#include "DynamicMesh/DynamicMesh3.h"

class UWormVoxelChunkComponent;

/**
 * Asynchroner Surface-Nets-Mesher-Task.
 * Läuft auf einem Worker-Thread (FNonAbandonableTask), erzeugt ein FDynamicMesh3
 * aus dem 16^3 SDF-Feld und liefert das Ergebnis über
 * AsyncTask(ENamedThreads::GameThread, ...) an die Chunk-Component zurück.
 */
class WORMSCORE_API FWormChunkMesherTask : public FNonAbandonableTask
{
public:
	FWormChunkMesherTask(
		UWormVoxelChunkComponent* InChunkComponent,
		FIntVector InChunkIndex,
		TArray<float> InDensityField,
		TArray<int32> InMaterialIdField,
		TMap<int32, FColor> InMaterialColors,
		float InVoxelSize);

	void DoWork();

	/** Worker-Thread-Affinität: klassischer Background-Task. */
	FORCEINLINE TStatId GetStatId() const
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(FWormChunkMesherTask, STATGROUP_ThreadPoolAsyncTasks);
	}

private:
	/** Surface-Nets-Erzeugung auf dem Worker-Thread. */
	void BuildSurfaceNetsMesh();

	/** GameThread-Callback: Mesh + Kollision auf die Component anwenden. */
	void ApplyMeshToComponentGameThread(TUniquePtr<UE::Geometry::FDynamicMesh3> InMesh);

	TWeakObjectPtr<UWormVoxelChunkComponent> ChunkComponent;

	FIntVector ChunkIndex;

	/** Snapshot des SDF-Feldes (Worker-Thread-sicher, by value). */
	TArray<float> DensityField;
	TArray<int32> MaterialIdField;

	/** MaterialId -> Oberflächfarbe (by value). */
	TMap<int32, FColor> MaterialColors;

	float VoxelSize;

	TUniquePtr<UE::Geometry::FDynamicMesh3> ResultMesh;
};