#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Communication/WormChatTypes.h"
#include "WormChatSubsystem.generated.h"

class AWormCharacter;
class UWormModManagerSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChatMessageReceived, const FWormChatMessage&, Message);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTacticalPingReceived, const FWormTacticalPing&, Ping);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTauntEventReceived, const FWormTauntEvent&, Event);

/**
 * Section D: In-Game Chat & Taunt-/Voicebank-Rad
 *
 * Server-authoritative Subsystem für:
 * - Team-/All-Chat (Text-Nachrichten, repliziert via GameState Multicast)
 * - Quick-Chat Pings (taktische Marker auf 3D-Karte)
 * - Emote-/Taunt-Rad (Animationen + Voicebank-Sound-Playback via WormsModSDK)
 *
 * Verwendet als UGameInstanceSubsystem; ruft GameState Multicast RPCs auf.
 */
UCLASS()
class WORMSCORE_API UWormChatSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Chat ---

	/** Sendet eine Chat-Nachricht (Team- oder All-Chat). */
	void SendChatMessage(const FString& SenderName, int32 SenderTeamIndex, EWormChatChannel Channel, const FString& MessageText);

	/** Receives a chat message (called from GameState Multicast RPC). */
	void HandleChatMessageReceived(const FWormChatMessage& Message);

	/** Alle Chat-Nachrichten des aktuellen Matches (HUD scroll). */
	const TArray<FWormChatMessage>& GetChatHistory() const { return ChatHistory; }

	/** Delegate: Neue Chat-Nachricht empfangen. */
	UPROPERTY(BlueprintAssignable, Category = "Chat")
	FOnChatMessageReceived OnChatMessageReceived;

	// --- Quick-Chat Pings ---

	/** Setzt einen taktischen Ping an einer Weltkoordinate. */
	void SendTacticalPing(const FString& SenderName, EWormPingType PingType, const FVector& WorldLocation);

	/** Receives a tactical ping (called from GameState Multicast RPC). */
	void HandleTacticalPingReceived(const FWormTacticalPing& Ping);

	/** Alle aktiven Pings (mit Restlebensdauer). */
	const TArray<FWormTacticalPing>& GetActivePings() const { return ActivePings; }

	/** Tickt Pings herunter (entfernt abgelaufene). */
	void TickPings(float DeltaTime);

	/** Delegate: Neuer taktischer Ping empfangen. */
	UPROPERTY(BlueprintAssignable, Category = "Chat")
	FOnTacticalPingReceived OnTacticalPingReceived;

	// --- Taunt-Rad ---

	/** Löst einen Taunt/Emote aus (Voicebank-Playback + Animation). */
	void SendTauntEvent(AWormCharacter* Taunter, EWormTauntType TauntType);

	/** Receives a taunt event (called from GameState Multicast RPC). */
	void HandleTauntEventReceived(const FWormTauntEvent& Event);

	/** Delegate: Neuer Taunt empfangen. */
	UPROPERTY(BlueprintAssignable, Category = "Chat")
	FOnTauntEventReceived OnTauntEventReceived;

	/** Map: TauntType → Voicebank EventTag (Standard-Mapping). */
	static FString GetEventTagForTauntType(EWormTauntType TauntType);

private:
	/** Cache des GameStates (für Multicast RPCs). */
	TWeakObjectPtr<AGameState> CachedGameState;

	/** Chat-History (max. 100 Nachrichten). */
	UPROPERTY()
	TArray<FWormChatMessage> ChatHistory;

	/** Aktive taktische Pings. */
	UPROPERTY()
	TArray<FWormTacticalPing> ActivePings;

	/** Voicebank-Subsystem (für Taunt-Sound-Playback; nullptr in Headless-Tests). */
	TWeakObjectPtr<UWormModManagerSubsystem> CachedModManager;
};