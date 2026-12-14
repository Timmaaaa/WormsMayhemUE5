#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "WormPerformanceProfiler.generated.h"

/**
 * P5.2: Performance & Memory-Hardening.
 * Singleton-Profiler für FPS-Tracking, Frame-Time-Distribution, Memory-Snapshots.
 * Verwendet in Automation-Tests zur Validierung von Cluster-Explosionen.
 */
UCLASS()
class WORMSCORE_API UWormPerformanceProfiler : public UObject
{
	GENERATED_BODY()

public:
	UWormPerformanceProfiler();

	/** Initialisiert den Profiler (setzt Statistiken zurück). */
	void Initialize();

	/** Startet eine Mess-Session. */
	void BeginMeasurement();

	/** Beendet die Mess-Session und aggregiert Statistiken. */
	void EndMeasurement();

	/** Ruft Frame-Delta auf und trackt Statistik (aufrufbar pro Frame). */
	void TickFrame(float DeltaTime);

	/** Liefert aktuelle FPS (1.0 / FrameTime). */
	float GetCurrentFPS() const;

	/** Liefert Durchschnitts-FPS der Mess-Session. */
	float GetAverageFPS() const;

	/** Liefert minimale FPS der Mess-Session (schlechtester Frame). */
	float GetMinFPS() const;

	/** Liefert maximale FPS der Mess-Session. */
	float GetMaxFPS() const;

	/** Liefert 95. Perzentil der Frame-Zeit (ms) — 95% der Frames waren schneller. */
	float GetFrameTime95thPercentile() const;

	/** Liefert Anzahl getrackter Frames. */
	int32 GetFrameCount() const;

	/** Liefert gemessene Actor-Count vor der Mess-Session. */
	int32 GetActorCountAtStart() const;

	/** Liefert gemessene Actor-Count nach der Mess-Session. */
	int32 GetActorCountAtEnd() const;

	/** Liefert Actor-Delta (End - Start). */
	int32 GetActorDelta() const;

	/** Prüft ob Session stabil ist (AverageFPS >= TargetFPS). */
	bool IsStable(float TargetFPS = 60.0f) const;

	/** Prüft ob keine Leaks (ActorDelta <= Tolerance). */
	bool HasMemoryLeaks(int32 Tolerance = 5) const;

	/** Liefert Singleton-Instanz (erstellt bei Bedarf). */
	static UWormPerformanceProfiler* Get();

private:
	/** Frame-Deltas der aktuellen Session (für Perzentil-Berechnung). */
	TArray<float> FrameTimeSamples;

	/** Aggregierte Statistik. */
	float AverageFrameTime = 0.0f;
	float MinFrameTime = FLT_MAX;
	float MaxFrameTime = 0.0f;

	int32 FrameCount = 0;

	int32 ActorCountStart = 0;
	int32 ActorCountEnd = 0;

	bool bMeasuring = false;

	/** Singleton-Instanz. */
	static TObjectPtr<UWormPerformanceProfiler> Instance;
};