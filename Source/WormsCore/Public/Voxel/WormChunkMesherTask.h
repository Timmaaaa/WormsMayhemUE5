#pragma once

#include "CoreMinimal.h"
#include "Async/AsyncWork.h"
#include "Templates/UniquePtr.h"

class UWormVoxelChunkComponent;

namespace UE { namespace Geometry { class FDynamicMesh3; } }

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
		FVector InChunkWorldOrigin,
		FIntVector InChunkIndex,
		TArray<float> InDensityField,
		TArray<int32> InMaterialIdField,
		TMap<int32, FColor> InMaterialColors,
		float InVoxelSize);

	/**
	 * Baut das Netz aus dem SDF-Feld.
	 * @param bApplyOnCallingThread true: SetMesh sofort auf dem aufrufenden Thread
	 *        (deterministisch, z.B. fuer Tests); false: Apply via AsyncTask auf dem GameThread.
	 */
	void DoWork(bool bApplyOnCallingThread = false);

	/** Worker-Thread-Affinität: klassischer Background-Task. */
	FORCEINLINE TStatId GetStatId() const
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(FWormChunkMesherTask, STATGROUP_ThreadPoolAsyncTasks);
	}

	/**
	 * Pure Surface-Nets-Erzeugung: SDF-Dichtfeld -> dreieckiges Oberflächennetz.
	 * Statisch und ohne UObject-Abhängigkeit, damit sie in Automationstests
	 * direkt mit synthetischen Feldern geprüft werden kann.
	 */
	static void BuildSurfaceNetsMesh(
		const TArray<float>& InDensityField,
		float InVoxelSize,
		UE::Geometry::FDynamicMesh3& OutMesh);

private:
	/** Weak ref for GameThread-only apply (never accessed on worker thread). */
	TWeakObjectPtr<UWormVoxelChunkComponent> ChunkComponent;

	/** Chunk world origin captured on the GameThread (avoids UObject access on worker thread). */
	FVector ChunkWorldOrigin;

	FIntVector ChunkIndex;

	/** Snapshot des SDF-Feldes (Worker-Thread-sicher, by value). */
	TArray<float> DensityField;
	TArray<int32> MaterialIdField;

	/** MaterialId -> Oberflächfarbe (by value). */
	TMap<int32, FColor> MaterialColors;

	float VoxelSize;

	TUniquePtr<UE::Geometry::FDynamicMesh3> ResultMesh;
};