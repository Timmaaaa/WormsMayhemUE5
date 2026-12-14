#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Performance/WormPerformanceProfiler.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsPerformanceProfilerBasic,
	"Worms.Performance.ProfilerBasic",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsPerformanceProfilerBasic::RunTest(const FString& Parameters)
{
	UWormPerformanceProfiler* Profiler = UWormPerformanceProfiler::Get();
	if (!TestTrue(TEXT("Profiler obtained"), Profiler != nullptr))
	{
		return false;
	}

	Profiler->BeginMeasurement();

	// Simulate 100 frames at 16.67ms (60 FPS).
	for (int32 i = 0; i < 100; ++i)
	{
		Profiler->TickFrame(0.01667f);
	}

	Profiler->EndMeasurement();

	// Validate metrics.
	TestEqual(TEXT("Frame count = 100"), Profiler->GetFrameCount(), 100);
	TestTrue(FString::Printf(TEXT("Average FPS >= 59 (got %.2f)"), Profiler->GetAverageFPS()), Profiler->GetAverageFPS() >= 59.0f);
	TestTrue(TEXT("IsStable(60) = true"), Profiler->IsStable(60.0f));

	// Test edge case: 0 frames.
	Profiler->BeginMeasurement();
	Profiler->EndMeasurement();
	TestEqual(TEXT("Frame count after reset = 0"), Profiler->GetFrameCount(), 0);
	TestEqual(TEXT("Average FPS after reset = 0"), Profiler->GetAverageFPS(), 0.0f);

	return true;
}

#endif // !UE_BUILD_SHIPPING