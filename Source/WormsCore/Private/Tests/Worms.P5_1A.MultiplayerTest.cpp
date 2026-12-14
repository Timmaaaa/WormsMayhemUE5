#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameState.h"
#include "GameMode/WormPlayerState.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51AGameStateCreation,
	"Worms.P5_1A.GameStateCreation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51AGameStateCreation::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Spawn GameState.
	AWormGameState* GameState = World->SpawnActor<AWormGameState>();
	if (!TestTrue(TEXT("GameState spawned"), GameState != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Verify defaults.
	TestEqual(TEXT("ActiveTeamIndex defaults to 0"), GameState->ActiveTeamIndex, 0);
	TestEqual(TEXT("ActiveWormIndex defaults to 0"), GameState->ActiveWormIndex, 0);
	TestEqual(TEXT("TurnTimeRemaining defaults to 0"), GameState->TurnTimeRemaining, 0.0f);
	TestEqual(TEXT("CompletedTurnCount defaults to 0"), GameState->CompletedTurnCount, 0);
	TestTrue(TEXT("ServerWindVelocity defaults to zero"), GameState->ServerWindVelocity.IsNearlyZero());
	TestFalse(TEXT("bMatchOver defaults to false"), GameState->bMatchOver);
	TestEqual(TEXT("WinningTeamIndex defaults to -1"), GameState->WinningTeamIndex, -1);
	TestEqual(TEXT("ServerWaterZ defaults to 0"), GameState->ServerWaterZ, 0.0f);
	TestEqual(TEXT("Team0WormCount defaults to 0"), GameState->Team0WormCount, 0);
	TestEqual(TEXT("Team1WormCount defaults to 0"), GameState->Team1WormCount, 0);

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51APlayerStateCreation,
	"Worms.P5_1A.PlayerStateCreation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51APlayerStateCreation::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Spawn PlayerState.
	AWormPlayerState* PlayerState = World->SpawnActor<AWormPlayerState>();
	if (!TestTrue(TEXT("PlayerState spawned"), PlayerState != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Verify defaults.
	TestEqual(TEXT("TeamIndex defaults to 0"), PlayerState->TeamIndex, 0);
	TestTrue(TEXT("PossessedWorm defaults to null"), PlayerState->PossessedWorm == nullptr);
	TestEqual(TEXT("PlayerScore defaults to 0"), PlayerState->PlayerScore, 0);
	TestEqual(TEXT("TeamWormCount defaults to 0"), PlayerState->TeamWormCount, 0);

	PlayerState->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51AWindReplication,
	"Worms.P5_1A.WindReplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51AWindReplication::RunTest(const FString& Parameters)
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

	// Test: Set wind.
	FVector TestWind(150.0f, -75.0f, 0.0f);
	GameState->SetServerWind(TestWind);
	TestTrue(TEXT("Wind vector set correctly"), GameState->ServerWindVelocity.Equals(TestWind));

	// Test: Update wind again.
	FVector NewWind(200.0f, 100.0f, 50.0f);
	GameState->SetServerWind(NewWind);
	TestTrue(TEXT("Wind vector updated correctly"), GameState->ServerWindVelocity.Equals(NewWind));

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51ATurnStateUpdate,
	"Worms.P5_1A.TurnStateUpdate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51ATurnStateUpdate::RunTest(const FString& Parameters)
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

	// Test: Update turn state.
	FGameplayTag TestPhaseTag = FGameplayTag::RequestGameplayTag(FName("Worms.Turn.Aim"));
	GameState->UpdateTurnState(1, 2, 25.5f, TestPhaseTag);
	TestEqual(TEXT("ActiveTeamIndex updated"), GameState->ActiveTeamIndex, 1);
	TestEqual(TEXT("ActiveWormIndex updated"), GameState->ActiveWormIndex, 2);
	TestEqual(TEXT("TurnTimeRemaining updated"), GameState->TurnTimeRemaining, 25.5f);
	TestTrue(TEXT("CurrentPhaseTag updated"), GameState->CurrentPhaseTag.MatchesTag(TestPhaseTag));

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51AMatchResult,
	"Worms.P5_1A.MatchResult",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51AMatchResult::RunTest(const FString& Parameters)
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

	// Test: Initially match not over.
	TestFalse(TEXT("Match should not be over initially"), GameState->bMatchOver);
	TestEqual(TEXT("WinningTeamIndex should be -1 initially"), GameState->WinningTeamIndex, -1);

	// Test: Set match result (Team 0 wins).
	GameState->SetMatchResult(0);
	TestTrue(TEXT("Match should be over after SetMatchResult"), GameState->bMatchOver);
	TestEqual(TEXT("WinningTeamIndex should be 0"), GameState->WinningTeamIndex, 0);

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING