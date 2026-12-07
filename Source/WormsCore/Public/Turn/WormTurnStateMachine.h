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

	/** Current state instance, or nullptr if no state is active. */
	UWormTurnStateBase* GetCurrentState() const { return CurrentState; }

	/** All states registered with this machine. */
	const TArray<TObjectPtr<UWormTurnStateBase>>& GetRegisteredStates() const { return RegisteredStates; }

	/** Register a state instance so it can be looked up by phase tag. */
	void RegisterState(UWormTurnStateBase* State);

	/** Look up a registered state by phase tag. Returns nullptr if not registered. */
	UWormTurnStateBase* FindStateByTag(const FGameplayTag& PhaseTag) const;

	/** Called from the owning actor's tick; forwards DeltaTime to the current state. */
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY()
	TObjectPtr<UWormTurnStateBase> CurrentState;

	UPROPERTY()
	TArray<TObjectPtr<UWormTurnStateBase>> RegisteredStates;
};