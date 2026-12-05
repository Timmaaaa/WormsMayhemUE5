#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "IWormSimulationBlocker.generated.h"

/**
 * Interface für Objekte, die die Simulation blockieren können.
 * Wird verwendet, um zu prüfen, ob alle Action-Physik (Projektil, Explosion) abgeschlossen ist.
 */
UINTERFACE(Blueprintable, meta = (BlueprintInternalUseOnly = "true"))
class WORMSCORE_API UWormSimulationBlocker : public UInterface
{
	GENERATED_BODY()
};

class WORMSCORE_API IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	/**
	 * Liefert true, wenn die Simulation (z.B. fliegendes Projektil) stabil ist und 
	 * die nächste Phase der State-Machine fortgesetzt werden darf.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Simulation")
	bool IsSimulationSettled() const;
};