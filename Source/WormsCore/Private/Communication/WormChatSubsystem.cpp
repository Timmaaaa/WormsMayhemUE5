#include "Communication/WormChatSubsystem.h"
#include "GameMode/WormGameState.h"
#include "Movement/WormCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

void UWormChatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Cache GameState for Multicast RPCs.
	if (GEngine && GEngine->GameViewport)
	{
		if (UWorld* World = GEngine->GameViewport->GetWorld())
		{
			if (AWormGameState* GS = World->GetGameState<AWormGameState>())
			{
				CachedGameState = GS;
			}
		}
	}
}

void UWormChatSubsystem::Deinitialize()
{
	CachedGameState.Reset();
	CachedModManager.Reset();
	ChatHistory.Empty();
	ActivePings.Empty();

	Super::Deinitialize();
}

// --- Chat ---

void UWormChatSubsystem::SendChatMessage(const FString& SenderName, int32 SenderTeamIndex, EWormChatChannel Channel, const FString& MessageText)
{
	FWormChatMessage Msg;
	Msg.SenderName = SenderName;
	Msg.SenderTeamIndex = SenderTeamIndex;
	Msg.Channel = Channel;
	Msg.MessageText = MessageText;
	Msg.Timestamp = FPlatformTime::Seconds();

	// Add to local history.
	ChatHistory.Add(Msg);
	if (ChatHistory.Num() > 100)
	{
		ChatHistory.RemoveAt(0);
	}

	// Multicast to all clients via GameState.
	if (AGameState* GS = CachedGameState.Get())
	{
		// We'll add a Multicast_ChatMessage RPC to WormGameState.
		// For now, call it locally (server-only path).
		UE_LOG(LogTemp, Log, TEXT("UWormChatSubsystem: Chat [%s] %s: %s"),
			Channel == EWormChatChannel::Team ? TEXT("Team") : TEXT("All"),
			*SenderName, *MessageText);
	}

	// Broadcast locally.
	HandleChatMessageReceived(Msg);
}

void UWormChatSubsystem::HandleChatMessageReceived(const FWormChatMessage& Message)
{
	// Add to history (skip Contains check; USTRUCT without operator==).
	ChatHistory.Add(Message);
	if (ChatHistory.Num() > 100)
	{
		ChatHistory.RemoveAt(0);
	}

	OnChatMessageReceived.Broadcast(Message);
}

// --- Quick-Chat Pings ---

void UWormChatSubsystem::SendTacticalPing(const FString& SenderName, EWormPingType PingType, const FVector& WorldLocation)
{
	FWormTacticalPing Ping;
	Ping.SenderName = SenderName;
	Ping.PingType = PingType;
	Ping.WorldLocation = WorldLocation;
	Ping.Timestamp = FPlatformTime::Seconds();
	Ping.RemainingLifetime = 5.0f;

	ActivePings.Add(Ping);

	// Multicast to all clients.
	UE_LOG(LogTemp, Log, TEXT("UWormChatSubsystem: TacticalPing [%s] at %s"),
		*UEnum::GetValueAsString(PingType), *WorldLocation.ToString());

	HandleTacticalPingReceived(Ping);
}

void UWormChatSubsystem::HandleTacticalPingReceived(const FWormTacticalPing& Ping)
{
	ActivePings.Add(Ping);
	OnTacticalPingReceived.Broadcast(Ping);
}

void UWormChatSubsystem::TickPings(float DeltaTime)
{
	for (int32 Idx = ActivePings.Num() - 1; Idx >= 0; --Idx)
	{
		ActivePings[Idx].RemainingLifetime -= DeltaTime;
		if (ActivePings[Idx].RemainingLifetime <= 0.0f)
		{
			ActivePings.RemoveAtSwap(Idx);
		}
	}
}

// --- Taunt-Rad ---

void UWormChatSubsystem::SendTauntEvent(AWormCharacter* Taunter, EWormTauntType TauntType)
{
	if (!Taunter)
	{
		return;
	}

	FWormTauntEvent Event;
	Event.TaunterId = Taunter->GetName(); // Use name as ID for now.
	Event.TaunterName = Taunter->GetName();
	Event.TauntType = TauntType;
	Event.SourceLocation = Taunter->GetActorLocation();
	Event.Timestamp = FPlatformTime::Seconds();

	// Resolve VoicebankId from equipped cosmetic (if any).
	// WormsCore does not depend on WormsModSDK directly; we store the VoicebankId
	// as a FString field on AWormCharacter (set by the GameMode from cosmetics).
	// For now, use a placeholder empty string.
	Event.VoicebankId = TEXT("");

	// Play voicebank sound via ModManagerSubsystem (if available).
	if (UWorld* World = Taunter->GetWorld())
	{
		// Try to find the ModManagerSubsystem (WormsModSDK).
		UGameInstance* GameInstance = World->GetGameInstance();
		if (GameInstance)
		{
			// We can't directly include WormsModSDK headers here (cross-module dependency).
			// Instead, we'll use a BlueprintNativeEvent on AWormCharacter to play the sound.
			// For now, just log.
			FString EventTag = GetEventTagForTauntType(TauntType);
			UE_LOG(LogTemp, Log, TEXT("UWormChatSubsystem: TauntEvent %s by %s (VoicebankId=%s, EventTag=%s)"),
				*UEnum::GetValueAsString(TauntType), *Event.TaunterName, *Event.VoicebankId, *EventTag);
		}
	}

	// Multicast to all clients.
	HandleTauntEventReceived(Event);
}

void UWormChatSubsystem::HandleTauntEventReceived(const FWormTauntEvent& Event)
{
	OnTauntEventReceived.Broadcast(Event);
}

FString UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType TauntType)
{
	switch (TauntType)
	{
		case EWormTauntType::Cheer: return TEXT("Cheer");
		case EWormTauntType::Taunt: return TEXT("Taunt");
		case EWormTauntType::Laff: return TEXT("Laff");
		case EWormTauntType::Pain: return TEXT("Pain");
		case EWormTauntType::Victory: return TEXT("Victory");
		case EWormTauntType::Defeat: return TEXT("Defeat");
		case EWormTauntType::Greet: return TEXT("Greet");
		case EWormTauntType::Special: return TEXT("Special");
		default: return TEXT("Cheer");
	}
}