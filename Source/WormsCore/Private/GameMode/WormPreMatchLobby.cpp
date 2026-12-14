#include "GameMode/WormPreMatchLobby.h"

void UWormPreMatchLobby::InitializeTeams(int32 TeamCount)
{
	TeamConfigs.Empty();
	for (int32 i = 0; i < TeamCount; ++i)
	{
		FWormLobbyTeamConfig Config;
		Config.TeamName = FString::Printf(TEXT("Team %d"), i + 1);
		Config.TeamColor = FLinearColor(
			FMath::FRand(),
			FMath::FRand(),
			FMath::FRand(),
			1.0f
		);
		TeamConfigs.Add(Config);
	}
}

void UWormPreMatchLobby::SetTeamName(int32 TeamIndex, const FString& Name)
{
	if (TeamConfigs.IsValidIndex(TeamIndex))
	{
		TeamConfigs[TeamIndex].TeamName = Name;
	}
}

void UWormPreMatchLobby::SetTeamColor(int32 TeamIndex, const FLinearColor& Color)
{
	if (TeamConfigs.IsValidIndex(TeamIndex))
	{
		TeamConfigs[TeamIndex].TeamColor = Color;
	}
}

void UWormPreMatchLobby::AddWormName(int32 TeamIndex, const FString& WormName)
{
	if (TeamConfigs.IsValidIndex(TeamIndex))
	{
		TeamConfigs[TeamIndex].WormNames.Add(WormName);
	}
}

void UWormPreMatchLobby::SetAIBotsForTeam(int32 TeamIndex, bool bUseBots)
{
	if (TeamConfigs.IsValidIndex(TeamIndex))
	{
		TeamConfigs[TeamIndex].bUseAIBotsForEmptySlots = bUseBots;
	}
}

const FWormLobbyTeamConfig& UWormPreMatchLobby::GetTeamConfig(int32 TeamIndex) const
{
	static FWormLobbyTeamConfig EmptyConfig;
	if (TeamConfigs.IsValidIndex(TeamIndex))
	{
		return TeamConfigs[TeamIndex];
	}
	return EmptyConfig;
}

void UWormPreMatchLobby::AddLocalPlayer(const FString& PlayerName)
{
	FWormLobbyPlayerSlot Slot;
	Slot.PlayerName = PlayerName;
	Slot.bIsLocalPlayer = true;
	Slot.TeamIndex = 0;
	PlayerSlots.Add(Slot);
	OnPlayerReadyChanged.Broadcast(PlayerSlots.Num() - 1);
}

void UWormPreMatchLobby::AddLocalPlayerWithTeam(const FString& PlayerName, int32 TeamIndex)
{
	FWormLobbyPlayerSlot Slot;
	Slot.PlayerName = PlayerName;
	Slot.bIsLocalPlayer = true;
	Slot.TeamIndex = TeamIndex;
	PlayerSlots.Add(Slot);
	OnPlayerReadyChanged.Broadcast(PlayerSlots.Num() - 1);
}

void UWormPreMatchLobby::AddRemotePlayer(const FString& PlayerName, int32 TeamIndex)
{
	FWormLobbyPlayerSlot Slot;
	Slot.PlayerName = PlayerName;
	Slot.bIsLocalPlayer = false;
	Slot.TeamIndex = TeamIndex;
	PlayerSlots.Add(Slot);
	OnPlayerReadyChanged.Broadcast(PlayerSlots.Num() - 1);
}

void UWormPreMatchLobby::SetPlayerReady(int32 PlayerIndex, bool bReady)
{
	if (PlayerSlots.IsValidIndex(PlayerIndex))
	{
		PlayerSlots[PlayerIndex].bIsReady = bReady;
		OnPlayerReadyChanged.Broadcast(PlayerIndex);

		if (AreAllPlayersReady())
		{
			OnAllPlayersReady.Broadcast();
		}
	}
}

void UWormPreMatchLobby::SetPlayerCosmetic(int32 PlayerIndex, UClass* CosmeticClass)
{
	if (PlayerSlots.IsValidIndex(PlayerIndex))
	{
		PlayerSlots[PlayerIndex].SelectedCosmetic = CosmeticClass;
	}
}

void UWormPreMatchLobby::SetLevelMap(const FString& MapPath)
{
	SelectedLevelMap = MapPath;
}

void UWormPreMatchLobby::SetSchemeAsset(UObject* Scheme)
{
	SelectedScheme = Scheme;
}

void UWormPreMatchLobby::SetCustomMap(const FString& WMapPath)
{
	SelectedWMap = WMapPath;
}

bool UWormPreMatchLobby::AreAllPlayersReady() const
{
	if (PlayerSlots.Num() == 0)
	{
		return false;
	}

	for (const FWormLobbyPlayerSlot& Slot : PlayerSlots)
	{
		if (!Slot.bIsReady)
		{
			return false;
		}
	}

	return true;
}

bool UWormPreMatchLobby::TryStartMatch()
{
	if (!AreAllPlayersReady())
	{
		return false;
	}

	if (!bMatchCountdownActive)
	{
		bMatchCountdownActive = true;
		OnLobbyReady.Broadcast();
		return true;
	}

	return false;
}

void UWormPreMatchLobby::AddTeamForTest(int32 Index)
{
	if (TeamConfigs.Num() <= Index)
	{
		TeamConfigs.SetNum(Index + 1);
	}
}

void UWormPreMatchLobby::AddPlayerForTest(const FString& Name, int32 TeamIdx)
{
	FWormLobbyPlayerSlot Slot;
	Slot.PlayerName = Name;
	Slot.TeamIndex = TeamIdx;
	Slot.bIsReady = false;
	PlayerSlots.Add(Slot);
}

void UWormPreMatchLobby::SetPlayerReadyForTest(int32 Index, bool bReady)
{
	if (PlayerSlots.IsValidIndex(Index))
	{
		PlayerSlots[Index].bIsReady = bReady;
	}
}