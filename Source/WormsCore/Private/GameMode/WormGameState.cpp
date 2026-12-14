#include "GameMode/WormGameState.h"

AWormGameState::AWormGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormGameState::SetServerWind(const FVector& NewWind)
{
	ServerWindVelocity = NewWind;
}

void AWormGameState::UpdateTurnState(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, const FGameplayTag& InPhaseTag)
{
	ActiveTeamIndex = InActiveTeam;
	ActiveWormIndex = InActiveWorm;
	TurnTimeRemaining = InTurnTimeRemaining;
	CurrentPhaseTag = InPhaseTag;
}

void AWormGameState::UpdateTeamCounts(const TArray<int32>& InTeamCounts)
{
	TeamWormCounts = InTeamCounts;
}

void AWormGameState::UpdateServerWaterZ(float InWaterZ)
{
	ServerWaterZ = InWaterZ;
}

void AWormGameState::SetMatchResult(int32 InWinningTeam)
{
	bMatchOver = true;
	WinningTeamIndex = InWinningTeam;
	Multicast_MatchOver(InWinningTeam);
}

void AWormGameState::SyncIslandSeed(int32 InSeed)
{
	Multicast_SyncIslandSeed(InSeed);
}

void AWormGameState::SyncCraterLog(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness)
{
	Multicast_SyncCraterLog(CraterCenters, CraterRadii, FalloffSharpness);
}

void AWormGameState::Multicast_SyncCraterHistory_Implementation(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii)
{
	// Client-side: receive crater data for terrain rebuild sync.
}

bool AWormGameState::Multicast_SyncCraterHistory_Validate(const TArray<FIntPoint>& CraterPositions, const TArray<float>& CraterRadii)
{
	return true;
}

void AWormGameState::Multicast_SyncIslandSeed_Implementation(int32 InSeed)
{
	// Client-seitig: Insel-Seed empfangen (für deterministische Terrain-Rekonstruktion).
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received IslandSeed=%d"), InSeed);
}

bool AWormGameState::Multicast_SyncIslandSeed_Validate(int32 InSeed)
{
	return true;
}

void AWormGameState::Multicast_SyncCraterLog_Implementation(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness)
{
	// Client-seitig: kompletten Krater-Log empfangen (Late-Join).
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received CraterLog (%d Krater)"), CraterCenters.Num());
}

bool AWormGameState::Multicast_SyncCraterLog_Validate(const TArray<FVector>& CraterCenters, const TArray<float>& CraterRadii, const TArray<float>& FalloffSharpness)
{
	return CraterCenters.Num() == CraterRadii.Num() && CraterCenters.Num() == FalloffSharpness.Num();
}

void AWormGameState::Multicast_UpdateTurnState_Implementation(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag)
{
	ActiveTeamIndex = InActiveTeam;
	ActiveWormIndex = InActiveWorm;
	TurnTimeRemaining = InTurnTimeRemaining;
	CurrentPhaseTag = InPhaseTag;
}

bool AWormGameState::Multicast_UpdateTurnState_Validate(int32 InActiveTeam, int32 InActiveWorm, float InTurnTimeRemaining, FGameplayTag InPhaseTag)
{
	return true;
}

void AWormGameState::Multicast_MatchOver_Implementation(int32 InWinningTeam)
{
	bMatchOver = true;
	WinningTeamIndex = InWinningTeam;
}

bool AWormGameState::Multicast_MatchOver_Validate(int32 InWinningTeam)
{
	return true;
}

// --- Section D: In-Game Chat & Taunt-/Voicebank-Rad ---

void AWormGameState::Multicast_ChatMessage_Implementation(const FWormChatMessage& Message)
{
	// Client-seitig: Chat-Nachricht empfangen.
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received ChatMessage from %s"), *Message.SenderName);
}

bool AWormGameState::Multicast_ChatMessage_Validate(const FWormChatMessage& Message)
{
	return !Message.MessageText.IsEmpty();
}

void AWormGameState::Multicast_TacticalPing_Implementation(const FWormTacticalPing& Ping)
{
	// Client-seitig: taktischen Ping empfangen.
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received TacticalPing from %s"), *Ping.SenderName);
}

bool AWormGameState::Multicast_TacticalPing_Validate(const FWormTacticalPing& Ping)
{
	return !Ping.SenderName.IsEmpty();
}

void AWormGameState::Multicast_TauntEvent_Implementation(const FWormTauntEvent& Event)
{
	// Client-seitig: Taunt-Event empfangen.
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received TauntEvent from %s"), *Event.TaunterName);
}

bool AWormGameState::Multicast_TauntEvent_Validate(const FWormTauntEvent& Event)
{
	return !Event.TaunterName.IsEmpty();
}

// --- Section D: Spectator-Modus ---

void AWormGameState::UpdateSpectatorMode(int32 PlayerStateId, int32 ModeInt)
{
	Multicast_SpectatorModeUpdate(PlayerStateId, ModeInt);
}

void AWormGameState::UpdateSpectatorCount(int32 NewCount)
{
	SpectatorCount = NewCount;
}

void AWormGameState::Multicast_SpectatorModeUpdate_Implementation(int32 PlayerStateId, int32 ModeInt)
{
	// Client-seitig: Spectator-Mode-Update empfangen.
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received SpectatorModeUpdate PlayerStateId=%d Mode=%d"), PlayerStateId, ModeInt);
}

bool AWormGameState::Multicast_SpectatorModeUpdate_Validate(int32 PlayerStateId, int32 ModeInt)
{
	return PlayerStateId >= 0 && ModeInt >= 0 && ModeInt <= 2;
}

// --- Section D: Action-Replay / Killcam ---

void AWormGameState::TriggerKillcam(const FWormKillcamTriggerEvent& Event)
{
	if (!HasAuthority())
	{
		return;
	}

	Multicast_KillcamTrigger(Event);
}

void AWormGameState::Multicast_KillcamTrigger_Implementation(const FWormKillcamTriggerEvent& Event)
{
	// Client-seitig: Killcam-Trigger empfangen — Zeitlupe + Kamera-Fokus starten.
	UE_LOG(LogTemp, Log, TEXT("AWormGameState: Client received KillcamTrigger Type=%d KillerPS=%d VictimPS=%d MultiKillCount=%d"),
		static_cast<int32>(Event.TriggerType), Event.KillerPlayerStateId, Event.VictimPlayerStateId, Event.MultiKillCount);
}

bool AWormGameState::Multicast_KillcamTrigger_Validate(const FWormKillcamTriggerEvent& Event)
{
	return Event.IsValid();
}