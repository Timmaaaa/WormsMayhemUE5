#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "Replay/WormKillcamTypes.h"
#include "WormGameMode.generated.h"

class UWormSchemeAsset;
class UWormTurnStateMachine;
class UWormTurnStateBase;
class AWormCharacter;
class AWormProjectileBase;
class UWormHUDWidget;
class UWormMainMenuWidget;
class UWormPayloadRegistry;
class ADirectionalLight;
class ASkyLight;
class AWormCratePickup;
class AWormCombatFeedback;
class AWormDestructibleProp;
class AWormVoxelWorld;
class AWormGameState;
class AWormPlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWormPossessed, AWormCharacter*, NewWorm);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTurnEnded);

UCLASS()
class WORMSCORE_API AWormGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWormGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scheme")
	TObjectPtr<UWormSchemeAsset> ActiveScheme;

	UPROPERTY(BlueprintReadOnly, Category = "Wind")
	FVector WindVelocity = FVector::ZeroVector;

	/** True, wenn der 2D-Modus aktiv ist (aus ActiveScheme->bIs2DMode in InitGame). */
	UPROPERTY(BlueprintReadOnly, Category = "2D")
	bool bIs2DModeActive = false;

	/** HUD-Klasse, die in StartPlay() für den lokalen PlayerController gespawnt wird (Paket E). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UWormHUDWidget> DefaultHUDWidgetClass;

	/** Instanz des gespawnten HUDs (nullptr in Commandlets/Headless-Tests). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UWormHUDWidget> HUDWidgetInstance;

	/** MainMenuWidget-Klasse für Hauptmenü-Navigation (P1.2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	TSubclassOf<UWormMainMenuWidget> DefaultMainMenuWidgetClass;

	/** Instanz des gespawnten MainMenuWidgets (nullptr in Commandlets/Headless-Tests). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWormMainMenuWidget> MainMenuWidgetInstance;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnWormPossessed OnWormPossessed;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnTurnEnded OnTurnEnded;

	// --- P5.1A: Server-Authoritative Replikation ---

public:
	/** Replizierter GameState (Turn-State, Wind, Match-Status). */
	UPROPERTY(BlueprintReadOnly, Category = "Network")
	TObjectPtr<AWormGameState> WormGameState;

	/** P5.1A: Sync Turn-State an GameState (server-only). */
	void SyncGameStateTurnState();

	/** P5.1A: Sync Wind an GameState (server-only). */
	void SyncGameStateWind();

	/** P5.1A: Sync Team-Counts an GameState (server-only). */
	void SyncGameStateTeamCounts();

	/** P5.1A: Sync Match-Ende an GameState (server-only). */
	void SyncGameStateMatchResult(int32 WinningTeamIndex);

	/** P5.1A: Get PlayerState for a Controller (casts to AWormPlayerState). */
	AWormPlayerState* GetWormPlayerState(AController* C) const;

	/** P5.1A: Sync Insel-Seed + Krater-Log an Clients (server-only, für Late-Join). */
	void SyncVoxelWorldState();

	/** Registriert ein aktives Projektil für Projektil-Kamera-Verfolgung (Paket E). */
	void RegisterActiveProjectile(AWormProjectileBase* Projectile);

	/** Fokus-Kamera auf Projektil während PostActionResolve (Paket E). */
	void FocusCameraOnProjectile();

	/**
	 * P2/P2.2: Baut zur Laufzeit die Detonations-Payloads aller Waffen-DAs unter
	 * /Game/Weapons ueber UWormPayloadRegistry (DefaultPayloadName -> FInstancedStruct).
	 * Idempotent; DAs mit bereits gesetzten Payloads bleiben unveraendert.
	 */
	void PopulateWeaponPayloads();

	/** Advances the turn cycle: TurnStart -> PlayerControl (or PostActionResolve on timeout). */
	void StartTurnCycle();

	/** Called when the active worm fired; switches to Retreat, then PostActionResolve. */
	void NotifyShotFired();

	/** Forces the remaining phases (PostActionResolve -> TurnEnd -> next worm). */
	void ForceResolveAndEndTurn();

	void PossessNextWorm();
	void RegisterWorm(AWormCharacter* Worm, int32 InTeamIndex);

	/** HUD-Zugriff: aktiver Wurm + Team-Queue (Paket E; headless tests). */
	TArray<AWormCharacter*> GetTeamQueue(int32 TeamIndex) const
	{
		TArray<AWormCharacter*> Result;
		const TArray<TObjectPtr<AWormCharacter>>& Queue = GetTeamQueueByIndex(TeamIndex);
		for (const TObjectPtr<AWormCharacter>& Worm : Queue)
		{
			if (Worm)
			{
				Result.Add(Worm.Get());
			}
		}
		return Result;
	}

	/** Removes an eliminated worm from the team queues. */
	void RemoveWormFromQueue(AWormCharacter* Worm);

	/** True while all team queues are empty (all worms eliminated). */
	bool AreAllWormsEliminated() const;

	/** Aborts the active player's turn immediately (e.g. fall damage during own turn). */
	void AbortActiveTurn();

	UFUNCTION()
	void HandleWormEliminated(AWormCharacter* DeadWorm);

	UFUNCTION()
	void HandleWormFallDamage(float DamageAmount, AActor* DamageCauser);

	UFUNCTION()
	void HandleProjectileLanded(const FVector& LandLocation);

	UFUNCTION(BlueprintPure, Category = "Turn")
	FGameplayTag GetCurrentPhaseTag() const;

	UFUNCTION(BlueprintPure, Category = "Turn")
	AWormCharacter* GetActiveWorm() const { return ActiveWorm; }

	UWormTurnStateMachine* GetTurnStateMachine() const { return TurnStateMachine; }

	// --- P5.2: Sudden Death & Wasseranstieg ---

	/** Anzahl begonnener Zuege (0 vor dem ersten Zug; hochgezaehlt bei jedem StartTurnCycle). */
	UFUNCTION(BlueprintPure, Category = "Turn")
	int32 GetCompletedTurnCount() const { return CompletedTurnCount; }

	/** Aktueller Wasserpegel (Z-Koordinate) fuer Sudden Death; StartPlay initialisiert ihn auf KillZ. */
	UFUNCTION(BlueprintPure, Category = "Turn")
	float GetCurrentWaterZ() const { return CurrentWaterZ; }

	/** Verbleibende Zugzeit in Sekunden (HUD-Countdown). */
	UFUNCTION(BlueprintPure, Category = "Turn")
	float GetTurnTimeRemaining() const { return TurnTimeRemaining; }

	/** True, sobald CompletedTurnCount >= Scheme->SuddenDeathTurnThreshold. */
	UFUNCTION(BlueprintPure, Category = "Turn")
	bool IsSuddenDeathActive() const;

	/** Erhoeht den Wasserpegel um Scheme->WaterRisePerTurn (nur bei aktivem Sudden Death). */
	void RaiseWaterLevel();

	// --- P5.2: Munitions-Limit & Turn-Skip ---

	/** Liefert die verbleibende Munition der aktuellen Waffe des Wurms (-1 = unendlich). */
	UFUNCTION(BlueprintPure, Category = "Weapons")
	int32 GetAmmoCount(AWormCharacter* Worm) const;

	/** Verbraucht 1 Schuss fuer die aktuelle Waffe des Wurms; false bei 0 Munition. */
	bool ConsumeAmmo(AWormCharacter* Worm);

	/** Setzt die Munition einer Waffe zurueck (-1 = unendlich; sonst Definition->AmmoCount). */
	void ResetWeaponAmmo(AWormCharacter* Worm);

	/** Bricht den aktiven Zug ab und gibt ihn an den naechsten Wurm (SkipTurn-Action). */
	void SkipActiveTurn();

	// --- P5.2: Airdrop-Crates ---

	/** Spawned eine Airdrop-Kiste an zufaelliger X-Position des aktiven Wurms (TurnStart). */
	void SpawnCrateForCurrentTurn();

	/** Alle aktiven Crate-Actoren (Test-/HUD-Zugriff). */
	TArray<AWormCratePickup*> GetActiveCrates() const { return ActiveCrates; }

	/** Paket E: Team-Queue-Größe (HUD-Match-Ende/Sieger-Bestimmung). */
	UFUNCTION(BlueprintPure, Category = "HUD")
	int32 GetTeamQueueSize(int32 TeamIndex) const { return GetTeamQueueByIndex(TeamIndex).Num(); }

	/** P2/P2.2: Registry-Zugriff (Headless-Tests). */
	UWormPayloadRegistry* GetPayloadRegistry() const { return PayloadRegistry; }

	// --- P2.3: Level-Props & Windböen ---

	/** Spawned Palm-/Barrel-/Brücken-Props aus der Voxel-Material-Registry (nach SpawnVoxelIsland). */
	void SpawnLevelProps();

	/** Aktuelle Windböen-Stärke (cm/s); in Tick gedämpft, bei WindGustStrength reset. */
	UFUNCTION(BlueprintPure, Category = "Wind")
	float GetWindGustStrength() const { return WindGustStrength; }

	/** Windböen-Auslöser (Level 3: plötzliche Windstöße). */
	void TriggerWindGust();

	// --- P2.1: Combat-Juice ---

	/** Spawned Explosion-VFX + Camera-Shake (CombatFeedback-Instanz). */
	void SpawnCombatFeedback(const FVector& ImpactPoint, float Intensity = 1.0f);

	/** Spawned Damage-Number-Widget (CombatFeedback-Instanz). */
	void SpawnDamageNumberAtLocation(const FVector& WorldLocation, float DamageAmount);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Turn")
	TObjectPtr<UWormTurnStateMachine> TurnStateMachine;

	/** P2/P2.2: Runtime-Registry fuer Waffen-Payload-Builder (builtin). */
	UPROPERTY()
	TObjectPtr<UWormPayloadRegistry> PayloadRegistry;

public:
	/** Startet den naechsten Zug (PossessNextWorm + StartTurnCycle). */
	void StartNextTurn();

	/** Beendet den aktuellen Zug (TurnEnd-Transition). */
	void AdvanceToTurnEnd();

	// --- P5.1D: Hot-Seat + Online Hybrid-Modus ---

	/** True, wenn Hot-Seat-Modus aktiv ist (mehrere lokale Controller an einem PC). */
	UPROPERTY(BlueprintReadOnly, Category = "Hybrid")
	bool bIsHotSeatActive = false;

	/** Anzahl lokaler Controller (Hot-Seat-Spieler; 1 = Standard). */
	UPROPERTY(BlueprintReadOnly, Category = "Hybrid")
	int32 LocalControllerCount = 0;

	/** Team-Zuweisung pro lokalem Controller-Index (0-basiert). */
	UPROPERTY(BlueprintReadOnly, Category = "Hybrid")
	TArray<int32> LocalControllerTeamAssignments;

	/** Override: PostLogin — weist jedem lokalen Controller ein Team zu. */
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Override: HandleStartingNewPlayer — Hot-Seat-Team-Zuweisung. */
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;

	/** Weist einem lokalen Controller ein Team zu (basierend auf Hot-Seat-Index). */
	void AssignLocalControllerTeam(APlayerController* PC, int32 TeamIndex);

	/** Gibt den Hot-Seat-Index eines PlayerControllers zurueck (-1 wenn nicht lokal). */
	int32 GetHotSeatIndex(APlayerController* PC) const;

	// --- Tournament: Fairness-Optionen ---

	/** True, wenn Meta-Perks deaktiviert sind (Pure Classic Rules; Host-Schalter). */
	UPROPERTY(BlueprintReadOnly, Category = "Tournament")
	bool bTournamentMetaPerksDisabled = false;

	/** True, wenn Spawn-Verteilung randomisiert ist. */
	UPROPERTY(BlueprintReadOnly, Category = "Tournament")
	bool bTournamentRandomSpawn = false;

	/** True, wenn Sudden-Death-Grace-Zug aktiv ist. */
	UPROPERTY(BlueprintReadOnly, Category = "Tournament")
	bool bTournamentSuddenDeathGrace = false;

	/** Maximale Runden (0 = kein Limit; Match-Ende bei Erreichen). */
	UPROPERTY(BlueprintReadOnly, Category = "Tournament")
	int32 TournamentMaxTurnLimit = 0;

	/** True, wenn das Turnier-Match-Ende durch Turn-Limit erreicht wurde. */
	UPROPERTY(BlueprintReadOnly, Category = "Tournament")
	bool bTournamentTurnLimitReached = false;

	/** Prueft ob Meta-Perks fuer einen Wurm angewendet werden duerfen. */
	bool ShouldApplyMetaPerks() const;

	/** Prueft ob ein Wurm nach Sudden-Death-Grace noch eliminiert werden darf. */
	bool ShouldEliminateForWater() const;

	/** Prueft ob das Turn-Limit erreicht wurde (Match-Ende). */
	bool IsTurnLimitReached() const;

	// --- P5.1G: Spectator-Modus & Join-in-Progress ---

	/** Markiert einen Spieler als Spectator (eliminiert). */
	void MarkPlayerAsSpectator(APlayerController* PC);

	/** Erlaubt Re-Join eines Spectators (nur wenn Team noch Wuermer hat). */
	bool AllowSpectatorRejoin(APlayerController* PC);

	/** Wechselt den Spectator-Modus eines Spielers. */
	void ChangeSpectatorMode(APlayerController* PC, int32 ModeInt);

	// --- Section E: Disconnect- & Crash-Recovery ---

	/** Override: Logout — erkannt wenn Spieler disconnectet. */
	virtual void Logout(AController* Exiting) override;

	/** Handlet einen Disconnect: AI-Übernahme oder saubere Queue-Entfernung. */
	void HandlePlayerDisconnect(AController* LeavingPlayer);

	/** Übernimmt den aktiven Wurm eines disconnecteten Spielers mit AI-Controller. */
	bool AssignAIControllerToWorm(AWormCharacter* Worm, int32 TeamIndex);

	/** True wenn AI-Übernahme bei Disconnect aktiv ist. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disconnect")
	bool bAIOntakeOnDisconnect = true;

private:
	void SetupTeamQueues();
	void EndCurrentTurn();
	void AdvanceToPlayerControl();
	void AdvanceToRetreat();
	void AdvanceToResolve();
	UWormTurnStateBase* FindStateByTagName(const TCHAR* TagName) const;
	void SpawnVoxelIsland();
	void SpawnWormsAtPlayerStarts();
	void SpawnHUDForLocalPlayer();
	void SpawnMainMenuWidget();
	void SpawnLightingFallback();
	void SpawnBridgeProps();
	void RaiseLavaLevel();

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team0Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team1Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team2Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team3Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team4Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team5Queue;

	/** Access the team queue by index (0-5). Returns nullptr for invalid indices. */
	const TArray<TObjectPtr<AWormCharacter>>& GetTeamQueueByIndex(int32 TeamIndex) const
	{
		switch (TeamIndex)
		{
			case 0: return Team0Queue;
			case 1: return Team1Queue;
			case 2: return Team2Queue;
			case 3: return Team3Queue;
			case 4: return Team4Queue;
			case 5: return Team5Queue;
			default: return Team0Queue;
		}
	}

	/** Access mutable team queue by index (0-5). Returns reference to Team0Queue for invalid indices. */
	TArray<TObjectPtr<AWormCharacter>>& GetTeamQueueByIndex(int32 TeamIndex)
	{
		switch (TeamIndex)
		{
			case 0: return Team0Queue;
			case 1: return Team1Queue;
			case 2: return Team2Queue;
			case 3: return Team3Queue;
			case 4: return Team4Queue;
			case 5: return Team5Queue;
			default: return Team0Queue;
		}
	}

	UPROPERTY()
	TArray<TObjectPtr<UWormTurnStateBase>> TurnStates;

	UPROPERTY()
	TObjectPtr<AWormCharacter> ActiveWorm;

	UPROPERTY()
	TArray<TObjectPtr<AWormProjectileBase>> ActiveProjectiles;

	TObjectPtr<AWormProjectileBase> CameraFollowProjectile;

	int32 CurrentTeamIndex = 0;
	int32 CurrentWormIndex = 0;

	float TurnTimeRemaining = 0.0f;
	bool bTurnActive = false;
	bool bShotFired = false;

	// --- P5.2 ---

	/** Zaehler begonnener Zuege (Sudden Death + Wasseranstieg). */
	int32 CompletedTurnCount = 0;

	/** Maximale Team-Anzahl (bis zu 6 Teams; Standard: 2). */
	int32 MaxTeamCount = 2;

	/** Würmer pro Team (Standard: 3; Echtzeit-Modus erzwingt 1). */
	int32 WormsPerTeam = 3;

	/** Wasserpegel-Z (Sudden Death); StartPlay: InitWaterPlane + KillZ. */
	float CurrentWaterZ = 0.0f;

	/** Sichtbare Wasser-Plane (Sudden Death); in StartPlay via SpawnWaterPlane erzeugt. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> WaterPlaneActor;

	// --- P2.3: Level-Props, Windböen & Lava ---

	/** Voxel-Welt-Referenz (für Prop-Scan nach SpawnVoxelIsland). */
	UPROPERTY(Transient)
	TObjectPtr<AWormVoxelWorld> VoxelWorldActor;

	/** Spawned Level-Props (Palmen, Fässer, Brücken). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AWormDestructibleProp>> LevelProps;

	/** Aktuelle Windböen-Stärke (cm/s), wird pro Zug auf WindGustStrength zurückgesetzt. */
	float WindGustStrength = 0.0f;

	/** Timer bis zum nächsten Windstoß (Sekunden; nur bei WindGustStrength > 0). */
	float WindGustTimer = 0.0f;

	/** Lava-Pegel-Z (Level 3 Sudden Death); Rise bei IslandType==2 pro Zug. */
	float CurrentLavaZ = 0.0f;

	/** Munition pro Waffe: Key = Wurf, Value = Waffendefinition-Pfad -> Rest-Munition (-1 = unendlich). */
	TMap<TObjectPtr<AWormCharacter>, TMap<FString, int32>> AmmoByWorm;

	/** Aktive Airdrop-Crates (TurnStart-Spawn; Einsammeln bei Wurf-Kollision). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AWormCratePickup>> ActiveCrates;

	void SpawnWaterPlane();

	// --- P2.4: Echtzeit-Modus (Liero-Style) ---

public:
	/** True, wenn der Echtzeit-Modus aktiv ist (aus ActiveScheme->bIsRealTimeMode in InitGame). */
	UPROPERTY(BlueprintReadOnly, Category = "RealTime")
	bool bIsRealTimeModeActive = false;

	/** Verbleibende Match-Zeit in Sekunden (Echtzeit-Modus; HUD-Countdown). */
	UPROPERTY(BlueprintReadOnly, Category = "RealTime")
	float RealTimeMatchTimeRemaining = 0.0f;

	/** Verbleibende Zeit bis Sudden-Death (Echtzeit-Modus; Wasseranstieg beschleunigt). */
	UPROPERTY(BlueprintReadOnly, Category = "RealTime")
	float RealTimeSuddenDeathTimeRemaining = 0.0f;

	/** True, wenn Sudden-Death im Echtzeit-Modus aktiv ist (Zeit abgelaufen). */
	UPROPERTY(BlueprintReadOnly, Category = "RealTime")
	bool bRealTimeSuddenDeathActive = false;

	/** Cooldown-Ende pro Waffe/Wurf (Sekunden; Echtzeit-Modus). */
	TMap<TObjectPtr<AWormCharacter>, float> WeaponCooldownByWorm;

	/** Prueft, ob ein Wurm aktuell im Cooldown ist (Echtzeit-Modus). */
	bool IsWormOnCooldown(AWormCharacter* Worm) const;

	// --- Section E: Server-side Anti-Cheat Validation ---

public:
	/** Server-side validation: can this worm fire? Checks turn ownership, ammo, charge range, retreat phase, cooldown. */
	bool CanFireWeapon(AWormCharacter* Worm) const;

	/** Server-side validated fire: runs CanFireWeapon, consumes ammo, clamps charge, spawns projectile. Returns false if rejected. */
	bool ValidateAndFire(AWormCharacter* Worm, const FVector& StartLocation, const FVector& Direction, float ChargePower);

private:
	/** Check if worm is the active turn owner (ActiveWorm == Worm). */
	bool IsWormTurnOwner(AWormCharacter* Worm) const;

	/** Check if current phase is Retreat (weapon lockout). */
	bool IsRetreatPhase() const;

private:
	// --- Section D: Action-Replay / Killcam ---

public:
	/** Record a kill for killcam detection. Called from HandleWormEliminated. */
	void RecordKill(AWormCharacter* Killer, AWormCharacter* Victim);

	/** Check if accumulated kills warrant a killcam trigger. */
	void CheckKillcamTrigger(AWormCharacter* Killer, AWormCharacter* Victim, bool bIsEnvironmental);

	/** Get the number of kills recorded in the current multi-kill window. */
	int32 GetRecentKillCount(int32 PlayerStateId) const;

private:
	/** Kill timestamps for multi-kill detection (PlayerStateId -> world time). */
	TMap<int32, TArray<float>> RecentKillTimestamps;

	/** Window duration for multi-kill detection (seconds). */
	float MultiKillWindowSeconds = 3.0f;

	/** Minimum kills in window to trigger MultiKill killcam. */
	int32 MultiKillThreshold = 2;

	/** Last killer's PlayerStateId for environmental kill attribution. */
	int32 LastActivePlayerStateId = -1;

	/** Last active worm's team index. */
	int32 LastActiveTeamIndex = -1;

private:
	// --- P2.1: Combat-Juice ---

	/** CombatFeedback-Instanz (Explosion-VFX, Camera-Shake, Damage-Numbers). */
	UPROPERTY(Transient)
	TObjectPtr<AWormCombatFeedback> CombatFeedbackActor;
};