#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormOpenWorldGameMode.h"
#include "World/WormFort.h"
#include "Progression/WormProgressionSubsystem.h"
#include "Settings/WormSaveGame.h"
#include "Movement/WormCharacter.h"
#include "Kismet/GameplayStatics.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldFortCaptureProgression,
	"Worms.OpenWorld.FortCaptureProgression",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldFortCaptureProgression::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Spawn progression subsystem (headless — need GameInstance outer for GameInstanceSubsystem).
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	World->SetGameInstance(GameInstance);

	UWormProgressionSubsystem* Progression = NewObject<UWormProgressionSubsystem>(GameInstance);
	Progression->AddToRoot();
	if (!TestTrue(TEXT("Progression subsystem exists"), Progression != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Test: Initially no forts captured.
	TestFalse(TEXT("Fort should not be captured initially"), Progression->IsFortCaptured(TEXT("TestFort")));
	TestEqual(TEXT("No forts captured initially"), Progression->GetCapturedFortNames().Num(), 0);

	// Test: Mark fort as captured.
	Progression->MarkFortCaptured(TEXT("TestFort"), EWormFortFaction::RostBrigade);
	TestTrue(TEXT("Fort should be captured after MarkFortCaptured()"), Progression->IsFortCaptured(TEXT("TestFort")));
	TestEqual(TEXT("One fort captured"), Progression->GetCapturedFortNames().Num(), 1);

	// Test: Boss blueprint unlocked.
	TestTrue(TEXT("Boss blueprint should be unlocked"), Progression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_RustBrigade")));

	// Test: Not all forts captured yet.
	TestFalse(TEXT("Not all forts captured yet"), Progression->AreAllFortsCaptured());

	// Test: Capture remaining forts.
	Progression->MarkFortCaptured(TEXT("TestFort2"), EWormFortFaction::TiefseeKorsaren);
	Progression->MarkFortCaptured(TEXT("TestFort3"), EWormFortFaction::ObsidianGarde);

	TestTrue(TEXT("All forts should be captured"), Progression->AreAllFortsCaptured());
	TestEqual(TEXT("Three forts captured"), Progression->GetCapturedFortNames().Num(), 3);

	// Test: Duplicate capture doesn't add again.
	Progression->MarkFortCaptured(TEXT("TestFort"), EWormFortFaction::RostBrigade);
	TestEqual(TEXT("Still three forts (no duplicate)"), Progression->GetCapturedFortNames().Num(), 3);

	// Cleanup.
	Progression->RemoveFromRoot();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldFastTravelPoints,
	"Worms.OpenWorld.FastTravelPoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldFastTravelPoints::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormOpenWorldGameMode* GameMode = World->SpawnActor<AWormOpenWorldGameMode>();
	if (!TestTrue(TEXT("GameMode spawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Reduce chunk grid for faster test.
	GameMode->ChunkGridDimensions = FIntVector(2, 2, 2);
	GameMode->IslandCount = 1;
	GameMode->WorldSeed = 54321;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// Check 3 forts spawned.
	TestEqual(TEXT("Should have spawned 3 forts"), GameMode->SpawnedForts.Num(), 3);

	// Test: No fast travel points initially (forts not captured).
	TestEqual(TEXT("No fast travel points initially"), GameMode->UnlockedFastTravelPoints.Num(), 0);

	// Test: Fast travel fails for non-captured fort.
	if (GameMode->SpawnedForts.Num() > 0)
	{
		AWormFort* Fort = GameMode->SpawnedForts[0];
		TestFalse(TEXT("Fast travel should fail for non-captured fort"), GameMode->FastTravelToFort(Fort));
	}

	// Cleanup.
	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldAreaUnlocking,
	"Worms.OpenWorld.AreaUnlocking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldAreaUnlocking::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Spawn progression subsystem (headless — need GameInstance outer for GameInstanceSubsystem).
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	World->SetGameInstance(GameInstance);

	UWormProgressionSubsystem* Progression = NewObject<UWormProgressionSubsystem>(GameInstance);
	Progression->AddToRoot();
	if (!TestTrue(TEXT("Progression subsystem exists"), Progression != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Test: Areas not unlocked initially.
	TestFalse(TEXT("Areas should not be unlocked initially"), Progression->AreAllFortsCaptured());

	// Test: Unlock all forts.
	Progression->MarkFortCaptured(TEXT("Fort1"), EWormFortFaction::RostBrigade);
	Progression->MarkFortCaptured(TEXT("Fort2"), EWormFortFaction::TiefseeKorsaren);
	Progression->MarkFortCaptured(TEXT("Fort3"), EWormFortFaction::ObsidianGarde);

	TestTrue(TEXT("Areas should be unlocked after all forts captured"), Progression->AreAllFortsCaptured());

	// Test: All boss blueprints unlocked.
	TestTrue(TEXT("Rust Brigade blueprint unlocked"), Progression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_RustBrigade")));
	TestTrue(TEXT("Abyss Corsairs blueprint unlocked"), Progression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_AbyssCorsairs")));
	TestTrue(TEXT("Obsidian Guard blueprint unlocked"), Progression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_ObsidianGuard")));

	// Cleanup.
	Progression->RemoveFromRoot();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsOpenWorldSaveGamePersistence,
	"Worms.OpenWorld.SaveGamePersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsOpenWorldSaveGamePersistence::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Spawn progression subsystem.
	UGameInstance* GameInstance = NewObject<UGameInstance>();
	World->SetGameInstance(GameInstance);

	UWormProgressionSubsystem* Progression = NewObject<UWormProgressionSubsystem>(GameInstance);
	Progression->AddToRoot();
	if (!TestTrue(TEXT("Progression subsystem exists"), Progression != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// --- Write progression state and save with explicit world. ---
	Progression->AddXP(500);
	Progression->AddCurrency(200);
	Progression->MarkFortCaptured(TEXT("FortA"), EWormFortFaction::RostBrigade);
	Progression->MarkFortCaptured(TEXT("FortB"), EWormFortFaction::TiefseeKorsaren);
	Progression->SaveProgressionWithWorld(World);

	// --- Create fresh subsystem to simulate reload. ---
	UWormProgressionSubsystem* FreshProgression = NewObject<UWormProgressionSubsystem>(GameInstance);
	FreshProgression->AddToRoot();
	if (!TestTrue(TEXT("Fresh subsystem created"), FreshProgression != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	FreshProgression->LoadProgressionWithWorld(World);

	// Verify XP survived.
	TestTrue(TEXT("XP should be > 0 after reload"), FreshProgression->GetXP() > 0);
	// Verify currency survived.
	TestTrue(TEXT("Currency should be > 0 after reload"), FreshProgression->GetCurrency() > 0);
	// Verify captured forts survived.
	TestTrue(TEXT("FortA should be captured after reload"), FreshProgression->IsFortCaptured(TEXT("FortA")));
	TestTrue(TEXT("FortB should be captured after reload"), FreshProgression->IsFortCaptured(TEXT("FortB")));
	TestFalse(TEXT("FortC should NOT be captured after reload"), FreshProgression->IsFortCaptured(TEXT("FortC")));
	// Verify boss blueprints survived.
	TestTrue(TEXT("BossBlueprint_RustBrigade should be unlocked after reload"), FreshProgression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_RustBrigade")));
	TestTrue(TEXT("BossBlueprint_AbyssCorsairs should be unlocked after reload"), FreshProgression->IsBossBlueprintUnlocked(TEXT("BossBlueprint_AbyssCorsairs")));

	// Cleanup.
	FreshProgression->RemoveFromRoot();
	Progression->RemoveFromRoot();
	World->DestroyWorld(false);

	// Delete test save slot to avoid polluting future tests.
	UGameplayStatics::DeleteGameInSlot(TEXT("WormsMayhemProgression"), 0);

	return true;
}

#endif // !UE_BUILD_SHIPPING