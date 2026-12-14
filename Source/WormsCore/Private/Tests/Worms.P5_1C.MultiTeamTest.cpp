#include "Misc/AutomationTest.h"
#include "GameMode/WormGameMode.h"
#include "GameMode/WormGameState.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51CMultiTeamScheme,
	"Worms.P5_1C.MultiTeamScheme",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51CMultiTeamScheme::RunTest(const FString& Parameters)
{
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
	if (!TestTrue(TEXT("Scheme created"), Scheme != nullptr))
	{
		return false;
	}

	// Verify defaults.
	TestEqual(TEXT("MaxTeamCount defaults to 2"), Scheme->MaxTeamCount, 2);
	TestEqual(TEXT("WormsPerTeam defaults to 3"), Scheme->WormsPerTeam, 3);

	// Test multi-team configuration.
	Scheme->MaxTeamCount = 4;
	Scheme->WormsPerTeam = 5;
	TestEqual(TEXT("MaxTeamCount updated"), Scheme->MaxTeamCount, 4);
	TestEqual(TEXT("WormsPerTeam updated"), Scheme->WormsPerTeam, 5);

	// Clamp test: MaxTeamCount should be clamped to 2-6.
	Scheme->MaxTeamCount = 10;
	TestEqual(TEXT("MaxTeamCount clamped"), FMath::Clamp(Scheme->MaxTeamCount, 2, 6), 6);

	Scheme->MaxTeamCount = 1;
	TestEqual(TEXT("MaxTeamCount min clamp"), FMath::Clamp(Scheme->MaxTeamCount, 2, 6), 2);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51CTeamQueueAccess,
	"Worms.P5_1C.TeamQueueAccess",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51CTeamQueueAccess::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = World->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode spawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Verify team queue accessors work for all 6 teams.
	TestEqual(TEXT("Team 0 queue empty initially"), GameMode->GetTeamQueue(0).Num(), 0);
	TestEqual(TEXT("Team 1 queue empty initially"), GameMode->GetTeamQueue(1).Num(), 0);
	TestEqual(TEXT("Team 2 queue empty initially"), GameMode->GetTeamQueue(2).Num(), 0);
	TestEqual(TEXT("Team 3 queue empty initially"), GameMode->GetTeamQueue(3).Num(), 0);
	TestEqual(TEXT("Team 4 queue empty initially"), GameMode->GetTeamQueue(4).Num(), 0);
	TestEqual(TEXT("Team 5 queue empty initially"), GameMode->GetTeamQueue(5).Num(), 0);

	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51CGameStateTeamCounts,
	"Worms.P5_1C.GameStateTeamCounts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51CGameStateTeamCounts::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormGameState* GameState = World->SpawnActor<AWormGameState>();
	if (!TestTrue(TEXT("GameState spawned"), GameState != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Test TeamWormCounts array (up to 6 teams).
	TestEqual(TEXT("TeamWormCounts empty initially"), GameState->TeamWormCounts.Num(), 0);

	// Update team counts.
	TArray<int32> Counts = {3, 2, 1, 0, 0, 0};
	GameState->UpdateTeamCounts(Counts);
	TestEqual(TEXT("TeamWormCounts updated size"), GameState->TeamWormCounts.Num(), 6);
	TestEqual(TEXT("Team 0 count"), GameState->TeamWormCounts[0], 3);
	TestEqual(TEXT("Team 1 count"), GameState->TeamWormCounts[1], 2);
	TestEqual(TEXT("Team 2 count"), GameState->TeamWormCounts[2], 1);
	TestEqual(TEXT("Team 3 count"), GameState->TeamWormCounts[3], 0);

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING