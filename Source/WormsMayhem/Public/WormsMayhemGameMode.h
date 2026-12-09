#pragma once

#include "CoreMinimal.h"
#include "GameMode/WormGameMode.h"
#include "WormsMayhemGameMode.generated.h"

/**
 * Concrete GameMode subclass in the primary game module.
 * Ensures reliable /Script/ package resolution in editor -game mode.
 */
UCLASS()
class AWormsMayhemGameMode : public AWormGameMode
{
	GENERATED_BODY()

public:
	AWormsMayhemGameMode();
};