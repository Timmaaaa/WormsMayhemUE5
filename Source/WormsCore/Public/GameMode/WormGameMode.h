#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "WormGameMode.generated.h"

class UWormSchemeAsset;
class UWormTurnStateMachine;
class UWormTurnStateBase;
class AWormCharacter;
class AWormProjectileBase;
class UWormHUDWidget;
class UWormPayloadRegistry;
class ADirectionalLight;
class ASkyLight;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scheme")
	TObjectPtr<UWormSchemeAsset> ActiveScheme;

	UPROPERTY(BlueprintReadOnly, Category = "Wind")
	FVector WindVelocity = FVector::ZeroVector;

	/** HUD-Klasse, die in StartPlay() für den lokalen PlayerController gespawnt wird (Paket E). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD")
	TSubclassOf<UWormHUDWidget> DefaultHUDWidgetClass;

	/** Instanz des gespawnten HUDs (nullptr in Commandlets/Headless-Tests). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD")
	TObjectPtr<UWormHUDWidget> HUDWidgetInstance;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnWormPossessed OnWormPossessed;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnTurnEnded OnTurnEnded;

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
		const TArray<TObjectPtr<AWormCharacter>>& Queue = TeamIndex == 0 ? Team0Queue : Team1Queue;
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

	/** True while both team queues are empty (all worms eliminated). */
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

	/** Paket E: Team-Queue-Größe (HUD-Match-Ende/Sieger-Bestimmung). */
	UFUNCTION(BlueprintPure, Category = "HUD")
	int32 GetTeamQueueSize(int32 TeamIndex) const
	{
		return TeamIndex == 0 ? Team0Queue.Num() : Team1Queue.Num();
	}

	/** P2/P2.2: Registry-Zugriff (Headless-Tests). */
	UWormPayloadRegistry* GetPayloadRegistry() const { return PayloadRegistry; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Turn")
	TObjectPtr<UWormTurnStateMachine> TurnStateMachine;

	/** P2/P2.2: Runtime-Registry fuer Waffen-Payload-Builder (builtin). */
	UPROPERTY()
	TObjectPtr<UWormPayloadRegistry> PayloadRegistry;

private:
	void SetupTeamQueues();
	void StartNextTurn();
	void EndCurrentTurn();
	void AdvanceToPlayerControl();
	void AdvanceToRetreat();
	void AdvanceToResolve();
	void AdvanceToTurnEnd();
	UWormTurnStateBase* FindStateByTagName(const TCHAR* TagName) const;
	void SpawnVoxelIsland();
	void SpawnWormsAtPlayerStarts();
	void SpawnHUDForLocalPlayer();
	void SpawnLightingFallback();

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team0Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team1Queue;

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
};