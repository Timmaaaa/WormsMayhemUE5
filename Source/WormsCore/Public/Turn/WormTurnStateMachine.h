#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "WormTurnStateMachine.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTurnPhaseChanged, FGameplayTag, OldPhase, FGameplayTag, NewPhase);

class UWormTurnStateBase;

UCLASS(ClassGroup=(Worms), meta=(BlueprintSpawnableComponent))
class WORMSCORE_API UWormTurnStateMachine : public UActorComponent
{
	GENERATED_BODY()

public:
	UWormTurnStateMachine();

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FOnTurnPhaseChanged OnTurnPhaseChanged;

	void TransitionState(UWormTurnStateBase* NewState);
	void TickState(float DeltaTime);

	FGameplayTag GetCurrentPhaseTag() const;

private:
	UPROPERTY()
	TObjectPtr<UWormTurnStateBase> CurrentState;
};