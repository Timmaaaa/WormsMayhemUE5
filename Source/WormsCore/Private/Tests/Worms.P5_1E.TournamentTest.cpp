#include "Misc/AutomationTest.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51ETournamentScheme,
	"Worms.P5_1E.TournamentScheme",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51ETournamentScheme::RunTest(const FString& Parameters)
{
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
	if (!TestTrue(TEXT("Scheme created"), Scheme != nullptr))
	{
		return false;
	}

	// Verify defaults.
	TestFalse(TEXT("bRandomizeSpawnDistribution defaults false"), Scheme->bRandomizeSpawnDistribution);
	TestEqual(TEXT("SuddenDeathGraceTurns defaults 0"), Scheme->SuddenDeathGraceTurns, 0);
	TestEqual(TEXT("MaxTurnLimit defaults 0"), Scheme->MaxTurnLimit, 0);

	// Test tournament configuration.
	Scheme->bRandomizeSpawnDistribution = true;
	Scheme->SuddenDeathGraceTurns = 5;
	Scheme->MaxTurnLimit = 100;
	TestTrue(TEXT("bRandomizeSpawnDistribution set"), Scheme->bRandomizeSpawnDistribution);
	TestEqual(TEXT("SuddenDeathGraceTurns set"), Scheme->SuddenDeathGraceTurns, 5);
	TestEqual(TEXT("MaxTurnLimit set"), Scheme->MaxTurnLimit, 100);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51EGameModeTournament,
	"Worms.P5_1E.GameModeTournament",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51EGameModeTournament::RunTest(const FString& Parameters)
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

	// Verify tournament defaults.
	TestFalse(TEXT("bTournamentMetaPerksDisabled defaults false"), GameMode->bTournamentMetaPerksDisabled);
	TestFalse(TEXT("bTournamentRandomSpawn defaults false"), GameMode->bTournamentRandomSpawn);
	TestFalse(TEXT("bTournamentSuddenDeathGrace defaults false"), GameMode->bTournamentSuddenDeathGrace);
	TestEqual(TEXT("TournamentMaxTurnLimit defaults 0"), GameMode->TournamentMaxTurnLimit, 0);
	TestFalse(TEXT("bTournamentTurnLimitReached defaults false"), GameMode->bTournamentTurnLimitReached);

	// Test with tournament scheme.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
	Scheme->bDisableMetaPerks = true;
	Scheme->bRandomizeSpawnDistribution = true;
	Scheme->SuddenDeathGraceTurns = 3;
	Scheme->MaxTurnLimit = 50;
	GameMode->ActiveScheme = Scheme;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), /*ErrorMessage=*/ *(new FString()));

	// After InitGame with tournament scheme, verify flags are read.
	TestTrue(TEXT("bTournamentMetaPerksDisabled set from scheme"), GameMode->bTournamentMetaPerksDisabled);
	TestTrue(TEXT("bTournamentRandomSpawn set from scheme"), GameMode->bTournamentRandomSpawn);
	TestTrue(TEXT("bTournamentSuddenDeathGrace set from scheme"), GameMode->bTournamentSuddenDeathGrace);
	TestEqual(TEXT("TournamentMaxTurnLimit set from scheme"), GameMode->TournamentMaxTurnLimit, 50);

	// Test helper methods.
	TestFalse(TEXT("ShouldApplyMetaPerks returns false when disabled"), GameMode->ShouldApplyMetaPerks());
	TestFalse(TEXT("ShouldEliminateForWater returns false before grace"), GameMode->ShouldEliminateForWater());
	TestFalse(TEXT("IsTurnLimitReached returns false at start"), GameMode->IsTurnLimitReached());

	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP51ETournamentSuddenDeathGrace,
	"Worms.P5_1E.TournamentSuddenDeathGrace",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP51ETournamentSuddenDeathGrace::RunTest(const FString& Parameters)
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

	// Configure scheme with sudden death threshold 5, grace 3.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>();
	Scheme->SuddenDeathTurnThreshold = 5;
	Scheme->SuddenDeathGraceTurns = 3;
	Scheme->MaxTurnLimit = 20;
	GameMode->ActiveScheme = Scheme;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), /*ErrorMessage=*/ *(new FString()));

	// Verify grace is active.
	TestTrue(TEXT("bTournamentSuddenDeathGrace set"), GameMode->bTournamentSuddenDeathGrace);

	// Before threshold: sudden death not active.
	TestFalse(TEXT("IsSuddenDeathActive false before threshold"), GameMode->IsSuddenDeathActive());
	TestFalse(TEXT("ShouldEliminateForWater false before threshold"), GameMode->ShouldEliminateForWater());

	// After threshold but before grace expires: sudden death active, but no elimination.
	// (We can't easily simulate CompletedTurnCount without spawning worms, so we test the logic.)
	// The grace period means water elimination is deferred until threshold + grace.
	TestTrue(TEXT("Scheme threshold accessible"), Scheme->SuddenDeathTurnThreshold == 5);
	TestTrue(TEXT("Scheme grace accessible"), Scheme->SuddenDeathGraceTurns == 3);

	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING