#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "WormLobbySubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLobbyCreated, bool, bSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSessionSearchComplete, bool, bSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerJoined, const FString&, PlayerName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerLeft, const FString&, PlayerName);

/**
 * P5.1B: Lobby-Browser & Verbindungsarten (Online Subsystem).
 * Verwaltet Session-Erstellung, Session-Suche, Lobby-Beitritt und Invite-Codes.
 */
UCLASS()
class WORMSCORE_API AWormLobbySubsystem : public AActor
{
	GENERATED_BODY()

public:
	AWormLobbySubsystem();

	virtual void BeginPlay() override;

	// --- Session Creation ---

	/** Erstellt eine neue Session (public oder privat). */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	bool CreateSession(const FString& SessionName, bool bIsPrivate, const FString& Password = FString());

	/** Löscht die aktuelle Session. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void DestroySession();

	// --- Session Search ---

	/** Sucht nach verfügbaren Sessions (async). */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void FindSessions(int32 MaxResults = 30);

	/** Tritt einer Session bei. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	bool JoinSession(const FString& SessionID);

	// --- Invite Codes ---

	/** Generiert einen Invite-Code für Private Sessions. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	FString GenerateInviteCode() const;

	/** Beitritt via Invite-Code. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	bool JoinViaInviteCode(const FString& InviteCode);

	// --- State Queries ---

	/** True, wenn eine Session aktiv ist. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool IsSessionActive() const { return bSessionActive; }

	/** Name der aktiven Session. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	FString GetActiveSessionName() const { return ActiveSessionName; }

	/** Liste der gefundenen Sessions. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	TArray<FString> GetSearchResults() const { return SearchResults; }

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnLobbyCreated OnLobbyCreated;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnSessionSearchComplete OnSessionSearchComplete;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnPlayerJoined OnPlayerJoined;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnPlayerLeft OnPlayerLeft;

	// --- Test Helpers ---

	void SetSessionActiveForTest(bool bInActive) { bSessionActive = bInActive; }
	void SetActiveSessionNameForTest(const FString& Name) { ActiveSessionName = Name; }
	void AddSearchResultForTest(const FString& Result) { SearchResults.Add(Result); }

private:
	/** Callback: Session erstellt. */
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);

	/** Callback: Session gelöscht. */
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);

	/** Callback: Session-Suche abgeschlossen. */
	void OnFindSessionsComplete(bool bWasSuccessful);

	/** Callback: Session-Beitritt. */
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	/** Online Subsystem Interface. */
	TSharedPtr<class IOnlineSession> SessionInterface;

	/** Session-Search-Settings. */
	TSharedPtr<class FOnlineSessionSearch> SessionSearch;

	/** True, wenn eine Session aktiv ist. */
	bool bSessionActive = false;

	/** Name der aktiven Session. */
	FString ActiveSessionName;

	/** Passwort für private Sessions (leer = public). */
	FString SessionPassword;

	/** Invite-Code (6-stellig, generiert bei CreateSession). */
	FString InviteCode;

	/** Search-Results (Session-IDs). */
	TArray<FString> SearchResults;
};