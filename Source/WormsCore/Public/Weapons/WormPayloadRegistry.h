#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Templates/Function.h"
#include "StructUtils/InstancedStruct.h"
#include "WormPayloadRegistry.generated.h"

class UScriptStruct;

DECLARE_DELEGATE_RetVal(FInstancedStruct, FWormPayloadBuilderDelegate);

UCLASS()
class WORMSCORE_API UWormPayloadRegistry : public UObject
{
	GENERATED_BODY()

public:
	void Initialize();

	/** Baut eine FInstancedStruct-Instanz aus dem Payload-Builder-Namen. */
	bool BuildPayload(const FString& PayloadName, FInstancedStruct& OutPayload) const;

	/** Registriert einen Payload-Builder. */
	void RegisterBuilder(const FString& Name, FWormPayloadBuilderDelegate&& Builder);

	/** Gibt alle registrierten Payload-Namen zurück. */
	TArray<FString> GetRegisteredPayloadNames() const;

private:
	TMap<FString, FWormPayloadBuilderDelegate> Builders;

	void RegisterBuiltinBuilders();
};