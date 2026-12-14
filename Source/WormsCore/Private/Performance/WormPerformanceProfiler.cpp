#include "Performance/WormPerformanceProfiler.h"

TObjectPtr<UWormPerformanceProfiler> UWormPerformanceProfiler::Instance = nullptr;

UWormPerformanceProfiler::UWormPerformanceProfiler()
{
}

UWormPerformanceProfiler* UWormPerformanceProfiler::Get()
{
	if (!Instance)
	{
		Instance = NewObject<UWormPerformanceProfiler>(GetTransientPackage(), TEXT("WormPerformanceProfiler"));
	}
	return Instance;
}

void UWormPerformanceProfiler::Initialize()
{
	FrameTimeSamples.Empty();
	AverageFrameTime = 0.0f;
	MinFrameTime = FLT_MAX;
	MaxFrameTime = 0.0f;
	FrameCount = 0;
	ActorCountStart = 0;
	ActorCountEnd = 0;
	bMeasuring = false;
}

void UWormPerformanceProfiler::BeginMeasurement()
{
	Initialize();
	bMeasuring = true;
}

void UWormPerformanceProfiler::EndMeasurement()
{
	if (FrameCount > 0)
	{
		AverageFrameTime = 0.0f;
		for (float Sample : FrameTimeSamples)
		{
			AverageFrameTime += Sample;
		}
		AverageFrameTime /= FrameCount;
	}

	bMeasuring = false;
}

void UWormPerformanceProfiler::TickFrame(float DeltaTime)
{
	if (!bMeasuring)
	{
		return;
	}

	FrameTimeSamples.Add(DeltaTime);
	FrameCount++;

	float FrameTimeMs = DeltaTime * 1000.0f;
	if (FrameTimeMs < MinFrameTime)
	{
		MinFrameTime = FrameTimeMs;
	}
	if (FrameTimeMs > MaxFrameTime)
	{
		MaxFrameTime = FrameTimeMs;
	}
}

float UWormPerformanceProfiler::GetCurrentFPS() const
{
	if (FrameTimeSamples.Num() == 0)
	{
		return 0.0f;
	}
	float LastFrameTime = FrameTimeSamples.Last();
	return LastFrameTime > 0.0f ? 1.0f / LastFrameTime : 0.0f;
}

float UWormPerformanceProfiler::GetAverageFPS() const
{
	return AverageFrameTime > 0.0f ? 1000.0f / AverageFrameTime : 0.0f;
}

float UWormPerformanceProfiler::GetMinFPS() const
{
	return MaxFrameTime > 0.0f ? 1000.0f / MaxFrameTime : 0.0f;
}

float UWormPerformanceProfiler::GetMaxFPS() const
{
	return MinFrameTime < FLT_MAX ? 1000.0f / MinFrameTime : 0.0f;
}

float UWormPerformanceProfiler::GetFrameTime95thPercentile() const
{
	if (FrameTimeSamples.Num() == 0)
	{
		return 0.0f;
	}

	TArray<float> Sorted = FrameTimeSamples;
	Sorted.Sort();

	int32 Index = FMath::FloorToInt(Sorted.Num() * 0.95f);
	Index = FMath::Clamp(Index, 0, Sorted.Num() - 1);

	return Sorted[Index];
}

int32 UWormPerformanceProfiler::GetFrameCount() const
{
	return FrameCount;
}

int32 UWormPerformanceProfiler::GetActorCountAtStart() const
{
	return ActorCountStart;
}

int32 UWormPerformanceProfiler::GetActorCountAtEnd() const
{
	return ActorCountEnd;
}

int32 UWormPerformanceProfiler::GetActorDelta() const
{
	return ActorCountEnd - ActorCountStart;
}

bool UWormPerformanceProfiler::IsStable(float TargetFPS) const
{
	return GetAverageFPS() >= TargetFPS;
}

bool UWormPerformanceProfiler::HasMemoryLeaks(int32 Tolerance) const
{
	return FMath::Abs(ActorCountEnd - ActorCountStart) <= Tolerance;
}