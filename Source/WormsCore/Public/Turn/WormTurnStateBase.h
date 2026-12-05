#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "WormTurnStateBase.generated.h"

class UWormTurnStateMachine;

/**
 * Basisklasse für Zustände der Runden-State-Machine.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew)
class WORMSCORE_API UWormTurnStateBase : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	FGameplayTag PhaseTag;

	virtual void OnEnterState(UWormTurnStateMachine* Machine);
	virtual void TickState(UWormTurnStateMachine* Machine, float DeltaTime);
	virtual void OnExitState(UWormTurnStateMachine* Machine);
};