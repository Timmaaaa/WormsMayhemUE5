#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "WormGameMode.generated.h"

class UWormSchemeAsset;
class UWormTurnStateMachine;
class UWormTurnStateBase;
class AWormCharacter;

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

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnWormPossessed OnWormPossessed;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnTurnEnded OnTurnEnded;

	void PossessNextWorm();
	void RegisterWorm(AWormCharacter* Worm, int32 InTeamIndex);

	UFUNCTION(BlueprintPure, Category = "Turn")
	FGameplayTag GetCurrentPhaseTag() const;

	UFUNCTION(BlueprintPure, Category = "Turn")
	AWormCharacter* GetActiveWorm() const { return ActiveWorm; }

	UWormTurnStateMachine* GetTurnStateMachine() const { return TurnStateMachine; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Turn")
	TObjectPtr<UWormTurnStateMachine> TurnStateMachine;

private:
	void SetupTeamQueues();
	void StartNextTurn();
	void EndCurrentTurn();
	void SpawnVoxelIsland();
	void SpawnWormsAtPlayerStarts();

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team0Queue;

	UPROPERTY()
	TArray<TObjectPtr<AWormCharacter>> Team1Queue;

	UPROPERTY()
	TArray<TObjectPtr<UWormTurnStateBase>> TurnStates;

	UPROPERTY()
	TObjectPtr<AWormCharacter> ActiveWorm;

	int32 CurrentTeamIndex = 0;
	int32 CurrentWormIndex = 0;

	float TurnTimeRemaining = 0.0f;
	bool bTurnActive = false;
};