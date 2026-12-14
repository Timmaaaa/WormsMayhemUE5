#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "WormPreMatchLobby.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLobbyReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerReadyChanged, int32, PlayerIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAllPlayersReady);

/** Team configuration for pre-match lobby. */
USTRUCT(BlueprintType)
struct FWormLobbyTeamConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	FString TeamName = TEXT("Team");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	FLinearColor TeamColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	TArray<FString> WormNames;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	TArray<TObjectPtr<UClass>> WormCosmetics;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	bool bUseAIBotsForEmptySlots = true;
};

/** Player slot in pre-match lobby. */
USTRUCT(BlueprintType)
struct FWormLobbyPlayerSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	FString PlayerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	int32 TeamIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	bool bIsReady = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	bool bIsLocalPlayer = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lobby")
	TObjectPtr<UClass> SelectedCosmetic;
};

/**
 * P5.1B: Pre-Match-Lobby-Screen.
 * Team-Konfiguration, Live-Vorschau, Level/Scheme-Auswahl, Ready-Check.
 */
UCLASS()
class WORMSCORE_API UWormPreMatchLobby : public UObject
{
	GENERATED_BODY()

public:
	// --- Team Configuration ---

	/** Setzt die Anzahl Teams und initialisiert Standard-Konfiguration. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void InitializeTeams(int32 TeamCount);

	/** Setzt Team-Name. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetTeamName(int32 TeamIndex, const FString& Name);

	/** Setzt Team-Farbe. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetTeamColor(int32 TeamIndex, const FLinearColor& Color);

	/** Fügt Wurm-Namen hinzu. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void AddWormName(int32 TeamIndex, const FString& WormName);

	/** Togglet KI-Bots für leere Slots. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetAIBotsForTeam(int32 TeamIndex, bool bUseBots);

	/** Gibt Team-Konfiguration zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	const FWormLobbyTeamConfig& GetTeamConfig(int32 TeamIndex) const;

	// --- Player Slots ---

	/** Fügt lokalen Spieler hinzu. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void AddLocalPlayer(const FString& PlayerName);

	/** Fügt lokalen Spieler mit explizitem Team hinzu (P5.1D Hot-Seat). */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void AddLocalPlayerWithTeam(const FString& PlayerName, int32 TeamIndex);

	/** Fügt Remote-Spieler hinzu (für Tests). */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void AddRemotePlayer(const FString& PlayerName, int32 TeamIndex);

	/** Setzt Player-Ready-Status. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetPlayerReady(int32 PlayerIndex, bool bReady);

	/** Setzt Cosmetic für Player. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetPlayerCosmetic(int32 PlayerIndex, UClass* CosmeticClass);

	/** Gibt alle Player-Slots zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	TArray<FWormLobbyPlayerSlot> GetAllPlayerSlots() const { return PlayerSlots; }

	/** Gibt Player-Count zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetPlayerCount() const { return PlayerSlots.Num(); }

	// --- Level/Scheme Selection ---

	/** Setzt Level-Map-Pfad. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetLevelMap(const FString& MapPath);

	/** Setzt Scheme-Asset. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetSchemeAsset(UObject* Scheme);

	/** Setzt Custom-Map (.wmap). */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void SetCustomMap(const FString& WMapPath);

	/** Gibt Level-Map zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	FString GetLevelMap() const { return SelectedLevelMap; }

	/** Gibt Scheme zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	UObject* GetSchemeAsset() const { return SelectedScheme; }

	/** Gibt Custom-Map zurück. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	FString GetCustomMap() const { return SelectedWMap; }

	// --- Ready Check ---

	/** Prüft ob alle Spieler ready sind. */
	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool AreAllPlayersReady() const;

	/** Startet Match-Countdown wenn alle ready. */
	UFUNCTION(BlueprintCallable, Category = "Lobby")
	bool TryStartMatch();

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnLobbyReady OnLobbyReady;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnPlayerReadyChanged OnPlayerReadyChanged;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnAllPlayersReady OnAllPlayersReady;

	// --- Test Helpers ---

	void AddTeamForTest(int32 Index);
	void AddPlayerForTest(const FString& Name, int32 TeamIdx);
	void SetPlayerReadyForTest(int32 Index, bool bReady);

private:
	/** Team-Konfigurationen. */
	TArray<FWormLobbyTeamConfig> TeamConfigs;

	/** Player-Slots. */
	TArray<FWormLobbyPlayerSlot> PlayerSlots;

	/** Selected Level-Map. */
	FString SelectedLevelMap;

	/** Selected Scheme-Asset. */
	UPROPERTY()
	UObject* SelectedScheme = nullptr;

	/** Selected Custom-Map (.wmap). */
	FString SelectedWMap;

	/** Match-Countdown aktiv. */
	bool bMatchCountdownActive = false;
};