#include "GameMode/WormLobbySubsystem.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Engine/Engine.h"

AWormLobbySubsystem::AWormLobbySubsystem()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormLobbySubsystem::BeginPlay()
{
	Super::BeginPlay();

	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	if (Subsystem)
	{
		SessionInterface = Subsystem->GetSessionInterface();
		if (SessionInterface.IsValid())
		{
			SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this, &AWormLobbySubsystem::OnCreateSessionComplete);
			SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this, &AWormLobbySubsystem::OnDestroySessionComplete);
			SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(this, &AWormLobbySubsystem::OnFindSessionsComplete);
			SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(this, &AWormLobbySubsystem::OnJoinSessionComplete);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] No online subsystem available (running in offline mode)."));
	}
}

bool AWormLobbySubsystem::CreateSession(const FString& SessionName, bool bIsPrivate, const FString& Password)
{
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] CreateSession: No session interface."));
		return false;
	}

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = false;
	Settings.bUsesPresence = true;
	Settings.bAllowInvites = true;
	Settings.NumPublicConnections = 8;
	Settings.bShouldAdvertise = !bIsPrivate;

	if (bIsPrivate)
	{
		Settings.bShouldAdvertise = false;
		SessionPassword = Password;
		InviteCode = GenerateInviteCode();

		Settings.Settings.Add(FName(TEXT("InviteCode")), FOnlineSessionSetting(InviteCode, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing));
	}

	const FName SessionNameFName(*SessionName);
	const bool bSuccess = SessionInterface->CreateSession(0, SessionNameFName, Settings);

	if (bSuccess)
	{
		ActiveSessionName = SessionName;
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] CreateSession started: %s (Private=%d)"), *SessionName, bIsPrivate);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[LobbySubsystem] CreateSession failed: %s"), *SessionName);
	}

	return bSuccess;
}

void AWormLobbySubsystem::DestroySession()
{
	if (SessionInterface.IsValid() && !ActiveSessionName.IsEmpty())
	{
		SessionInterface->DestroySession(FName(*ActiveSessionName));
	}
}

void AWormLobbySubsystem::FindSessions(int32 MaxResults)
{
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] FindSessions: No session interface."));
		OnSessionSearchComplete.Broadcast(false);
		return;
	}

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = MaxResults;
	SessionSearch->QuerySettings.Set(FName(TEXT("presence")), true, EOnlineComparisonOp::Equals);

	const bool bSuccess = SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());

	if (!bSuccess)
	{
		UE_LOG(LogTemp, Error, TEXT("[LobbySubsystem] FindSessions failed."));
		OnSessionSearchComplete.Broadcast(false);
	}
}

bool AWormLobbySubsystem::JoinSession(const FString& SessionID)
{
	if (!SessionInterface.IsValid() || !SessionSearch.IsValid() || SessionSearch->SearchResults.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] JoinSession: No session interface or search results."));
		return false;
	}

	const bool bSuccess = SessionInterface->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[0]);

	if (bSuccess)
	{
		ActiveSessionName = SessionID;
		bSessionActive = true;
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] JoinSession started: %s"), *SessionID);
	}

	return bSuccess;
}

FString AWormLobbySubsystem::GenerateInviteCode() const
{
	const FString Chars = TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
	FString Code;
	for (int32 i = 0; i < 6; ++i)
	{
		Code += Chars[FMath::RandRange(0, Chars.Len() - 1)];
	}
	return Code;
}

bool AWormLobbySubsystem::JoinViaInviteCode(const FString& InInviteCode)
{
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] JoinViaInviteCode: No session interface."));
		return false;
	}

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = 100;
	SessionSearch->QuerySettings.Set(FName(TEXT("InviteCode")), InInviteCode, EOnlineComparisonOp::Equals);

	const bool bSearchSuccess = SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());

	if (bSearchSuccess && SessionSearch->SearchResults.Num() > 0)
	{
		return JoinSession(SessionSearch->SearchResults[0].GetSessionIdStr());
	}

	UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] JoinViaInviteCode: No session found for code %s"), *InInviteCode);
	return false;
}

void AWormLobbySubsystem::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	bSessionActive = bWasSuccessful;
	OnLobbyCreated.Broadcast(bWasSuccessful);

	if (bWasSuccessful)
	{
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] Session created: %s"), *SessionName.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[LobbySubsystem] Session creation failed: %s"), *SessionName.ToString());
	}
}

void AWormLobbySubsystem::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	bSessionActive = false;
	ActiveSessionName.Empty();
	SessionPassword.Empty();
	InviteCode.Empty();

	if (bWasSuccessful)
	{
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] Session destroyed: %s"), *SessionName.ToString());
	}
}

void AWormLobbySubsystem::OnFindSessionsComplete(bool bWasSuccessful)
{
	SearchResults.Empty();

	if (bWasSuccessful && SessionSearch.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
		{
			SearchResults.Add(Result.GetSessionIdStr());
		}
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] Found %d sessions."), SearchResults.Num());
	}

	OnSessionSearchComplete.Broadcast(bWasSuccessful);
}

void AWormLobbySubsystem::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (Result == EOnJoinSessionCompleteResult::Success)
	{
		bSessionActive = true;
		ActiveSessionName = SessionName.ToString();
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] Joined session: %s"), *SessionName.ToString());
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[LobbySubsystem] Join session failed: %s (Result=%d)"), *SessionName.ToString(), static_cast<int32>(Result));
	}
}

void AWormLobbySubsystem::ValidateModChecksums(const TMap<FString, FString>& LocalModHashes, const TMap<FString, FString>& ServerModHashes)
{
	MismatchedModIds.Empty();
	bChecksumWarningsActive = false;

	if (ServerModHashes.IsEmpty())
	{
		return;
	}

	for (const auto& Pair : ServerModHashes)
	{
		const FString* LocalHash = LocalModHashes.Find(Pair.Key);
		if (!LocalHash || *LocalHash != Pair.Value)
		{
			MismatchedModIds.Add(Pair.Key);
		}
	}

	if (MismatchedModIds.Num() > 0)
	{
		bChecksumWarningsActive = true;
		UE_LOG(LogTemp, Warning, TEXT("[LobbySubsystem] Mod checksum mismatch: %d mods differ from server"), MismatchedModIds.Num());
		OnModChecksumMismatch.Broadcast(MismatchedModIds);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("[LobbySubsystem] All mod checksums match server"));
	}
}