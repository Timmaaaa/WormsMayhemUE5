#if !UE_BUILD_SHIPPING

#include "Misc/AutomationTest.h"
#include "GameMode/WormPreMatchLobby.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormPreMatchLobbyTest, "Worms.P5.1B.PreMatchLobby", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormPreMatchLobbyTest::RunTest(const FString& Parameters)
{
	UWormPreMatchLobby* Lobby = NewObject<UWormPreMatchLobby>();
	if (!TestNotNull(TEXT("Lobby created"), Lobby))
	{
		return false;
	}

	// Test team initialization.
	Lobby->InitializeTeams(2);
	const FWormLobbyTeamConfig& Team0 = Lobby->GetTeamConfig(0);
	TestEqual(TEXT("Team 0 name"), Team0.TeamName, FString("Team 1"));
	TestEqual(TEXT("Team 1 name"), Lobby->GetTeamConfig(1).TeamName, FString("Team 2"));

	// Test team name/color setting.
	Lobby->SetTeamName(0, TEXT("Red Team"));
	Lobby->SetTeamColor(0, FLinearColor::Red);
	TestEqual(TEXT("Team 0 name updated"), Lobby->GetTeamConfig(0).TeamName, FString("Red Team"));
	TestEqual(TEXT("Team 0 color red"), Lobby->GetTeamConfig(0).TeamColor.R, 1.0f);

	// Test worm names.
	Lobby->AddWormName(0, TEXT("Wormy"));
	Lobby->AddWormName(0, TEXT("Snek"));
	TestEqual(TEXT("Team 0 worm count"), Lobby->GetTeamConfig(0).WormNames.Num(), 2);

	// Test AI bots toggle.
	Lobby->SetAIBotsForTeam(0, true);
	TestEqual(TEXT("AI bots enabled"), Lobby->GetTeamConfig(0).bUseAIBotsForEmptySlots, true);

	// Test player slots.
	Lobby->AddLocalPlayer(TEXT("LocalPlayer"));
	TestEqual(TEXT("Player count after local"), Lobby->GetPlayerCount(), 1);

	Lobby->AddRemotePlayer(TEXT("RemotePlayer"), 1);
	TestEqual(TEXT("Player count after remote"), Lobby->GetPlayerCount(), 2);

	// Test ready check.
	Lobby->SetPlayerReadyForTest(0, true);
	TestEqual(TEXT("Not all ready yet"), Lobby->AreAllPlayersReady(), false);

	Lobby->SetPlayerReadyForTest(1, true);
	TestEqual(TEXT("All ready now"), Lobby->AreAllPlayersReady(), true);

	// Test level/scheme selection.
	Lobby->SetLevelMap(TEXT("/Game/Maps/TestIsland"));
	Lobby->SetCustomMap(TEXT("/Game/CustomMaps/MyMap.wmap"));
	TestEqual(TEXT("Level map set"), Lobby->GetLevelMap(), FString("/Game/Maps/TestIsland"));
	TestEqual(TEXT("Custom map set"), Lobby->GetCustomMap(), FString("/Game/CustomMaps/MyMap.wmap"));

	// Test match start.
	bool bMatchStarted = Lobby->TryStartMatch();
	TestEqual(TEXT("Match started"), bMatchStarted, true);

	// Test double start prevention.
	bool bDoubleStart = Lobby->TryStartMatch();
	TestEqual(TEXT("Double start prevented"), bDoubleStart, false);

	return true;
}

#endif // !UE_BUILD_SHIPPING