#include "Weapons/WormPayloadRegistry.h"
#include "Weapons/WormPayloadEffect.h"

void UWormPayloadRegistry::Initialize()
{
	RegisterBuiltinBuilders();
}

void UWormPayloadRegistry::RegisterBuiltinBuilders()
{
	Builders.Add(TEXT("Crater"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormCraterPayload P;
		P.CraterRadius = 250.0f;
		P.FalloffSharpness = 1.0f;
		return FInstancedStruct::Make(P);
	}));

	Builders.Add(TEXT("Knockback"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormKnockbackPayload P;
		P.KnockbackForce = 800.0f;
		return FInstancedStruct::Make(P);
	}));

	Builders.Add(TEXT("Cluster"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormClusterPayload P;
		P.ClusterCount = 5;
		return FInstancedStruct::Make(P);
	}));

	Builders.Add(TEXT("Status"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormStatusPayload P;
		P.Duration = 5.0f;
		return FInstancedStruct::Make(P);
	}));
}

bool UWormPayloadRegistry::BuildPayload(const FString& PayloadName, FInstancedStruct& OutPayload) const
{
	if (const FWormPayloadBuilderDelegate* Builder = Builders.Find(PayloadName))
	{
		OutPayload = Builder->Execute();
		return true;
	}
	return false;
}

void UWormPayloadRegistry::RegisterBuilder(const FString& Name, FWormPayloadBuilderDelegate&& Builder)
{
	Builders.Add(Name, MoveTemp(Builder));
}

TArray<FString> UWormPayloadRegistry::GetRegisteredPayloadNames() const
{
	TArray<FString> Names;
	Builders.GetKeys(Names);
	return Names;
}