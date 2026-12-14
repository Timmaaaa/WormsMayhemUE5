#pragma once

#include "CoreMinimal.h"
#include "WormChatTypes.generated.h"

/**
 * Section D: In-Game Chat & Taunt-/Voicebank-Rad
 *
 * Chat-Kanäle: Team-Chat, All-Chat (Spieler-Chat).
 * Quick-Chat: Taktische Ping-Marker auf 3D-Karte.
 * Taunt-Rad: Emote-/Taunt-Animationen + Voicebank-Sound-Playback.
 */

/** Chat-Kanal-Typ. */
UENUM(BlueprintType)
enum class EWormChatChannel : uint8
{
	Team UMETA(DisplayName = "Team Chat"),
	All UMETA(DisplayName = "All Chat"),
	System UMETA(DisplayName = "System Message")
};

/** Taunt-/Emote-Typ (Voicebank EventTags). */
UENUM(BlueprintType)
enum class EWormTauntType : uint8
{
	Cheer UMETA(DisplayName = "Cheer"),
	Taunt UMETA(DisplayName = "Taunt"),
	Laff UMETA(DisplayName = "Laff"),
	Pain UMETA(DisplayName = "Pain"),
	Victory UMETA(DisplayName = "Victory"),
	Defeat UMETA(DisplayName = "Defeat"),
	Greet UMETA(DisplayName = "Greet"),
	Special UMETA(DisplayName = "Special Taunt")
};

/** Quick-Chat Ping-Typ (taktische Marker). */
UENUM(BlueprintType)
enum class EWormPingType : uint8
{
	Attack UMETA(DisplayName = "Attack Here"),
	Defend UMETA(DisplayName = "Defend Here"),
	Move UMETA(DisplayName = "Move Here"),
	Danger UMETA(DisplayName = "Danger"),
	Coordinate UMETA(DisplayName = "Coordinate Attack")
};

/** Eine Chat-Nachricht (repliziert via GameState Multicast RPC). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormChatMessage
{
	GENERATED_BODY()

	/** Sender-Spillernamen (oder "System"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SenderName;

	/** Sender-Team-Index (-1 für System). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SenderTeamIndex = -1;

	/** Chat-Kanal. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWormChatChannel Channel = EWormChatChannel::Team;

	/** Nachrichtentext. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString MessageText;

	/** Zeitstempel (Sekunden seit Epoch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Timestamp = 0.0f;
};

/** Ein taktischer Quick-Chat Ping (repliziert via GameState Multicast RPC). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormTacticalPing
{
	GENERATED_BODY()

	/** Welcher Spieler hat den Ping gesetzt (Spillername). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SenderName;

	/** Ping-Typ. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWormPingType PingType = EWormPingType::Attack;

	/** Weltkoordinate des Pings (3D-Karte). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector WorldLocation = FVector::ZeroVector;

	/** Zeitstempel (Sekunden seit Epoch). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Timestamp = 0.0f;

	/** Restlebensdauer in Sekunden (HUD fade-out). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RemainingLifetime = 5.0f;
};

/** Ein Emote-/Taunt-Trigger (repliziert via GameState Multicast RPC). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormTauntEvent
{
	GENERATED_BODY()

	/** Wer hat den Taunt ausgelöst (Wurm-Actor-Referenz als FString für HUD). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TaunterId;

	/** Spillername des Taunters (für HUD). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString TaunterName;

	/** Taunt-Typ (bestimmt Animation + Voicebank EventTag). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EWormTauntType TauntType = EWormTauntType::Cheer;

	/** Voicebank-ID des Taunters (wenn Cosmetic Voicebank ausgerüstet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString VoicebankId;

	/** Weltkoordinate des Taunters (für räumliches Audio). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector SourceLocation = FVector::ZeroVector;

	/** Zeitstempel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Timestamp = 0.0f;
};