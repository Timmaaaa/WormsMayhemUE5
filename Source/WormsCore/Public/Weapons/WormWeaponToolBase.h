#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormWeaponToolBase.generated.h"

UCLASS()
class WORMSCORE_API AWormWeaponToolBase : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormWeaponToolBase();

	virtual bool IsSimulationSettled_Implementation() const;
};