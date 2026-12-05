#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormProjectileBase.generated.h"

class UWormBallisticsComponent;

UCLASS()
class WORMSCORE_API AWormProjectileBase : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormProjectileBase();

	virtual bool IsSimulationSettled_Implementation() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ballistics")
	TObjectPtr<UWormBallisticsComponent> BallisticsComponent;

	virtual void BeginPlay() override;
};