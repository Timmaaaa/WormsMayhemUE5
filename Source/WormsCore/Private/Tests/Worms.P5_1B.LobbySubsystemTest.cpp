#if !UE_BUILD_SHIPPING

#include "Misc/AutomationTest.h"
#include "GameMode/WormLobbySubsystem.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormLobbySubsystemTest, "Worms.P5.1B.LobbySubsystem", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormLobbySubsystemTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world created"), TestWorld))
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("TestLobbySubsystem");
	AWormLobbySubsystem* LobbySubsystem = TestWorld->SpawnActor<AWormLobbySubsystem>(AWormLobbySubsystem::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!TestNotNull(TEXT("Test lobby subsystem spawned"), LobbySubsystem))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Verify initial state.
	TestEqual(TEXT("Session not active initially"), LobbySubsystem->IsSessionActive(), false);
	TestEqual(TEXT("Active session name empty initially"), LobbySubsystem->GetActiveSessionName(), FString(""));
	TestEqual(TEXT("Search results empty initially"), LobbySubsystem->GetSearchResults().Num(), 0);

	// Test SetSessionActiveForTest.
	LobbySubsystem->SetSessionActiveForTest(true);
	TestEqual(TEXT("Session active after test setter"), LobbySubsystem->IsSessionActive(), true);

	LobbySubsystem->SetSessionActiveForTest(false);
	TestEqual(TEXT("Session inactive after test setter"), LobbySubsystem->IsSessionActive(), false);

	// Test SetActiveSessionNameForTest.
	LobbySubsystem->SetActiveSessionNameForTest(TEXT("TestSession"));
	TestEqual(TEXT("Active session name set"), LobbySubsystem->GetActiveSessionName(), FString("TestSession"));

	// Test AddSearchResultForTest.
	LobbySubsystem->AddSearchResultForTest(TEXT("Session1"));
	LobbySubsystem->AddSearchResultForTest(TEXT("Session2"));
	TestEqual(TEXT("Search results added"), LobbySubsystem->GetSearchResults().Num(), 2);

	// Cleanup
	LobbySubsystem->Destroy();
	TestWorld->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING