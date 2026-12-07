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

	// Paket B: Explosion mit Schaden + Knockback (Test: Worms.Weapons.Payloads.KnockbackAndDamage)
	Builders.Add(TEXT("KnockbackAndDamage"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormKnockbackPayload P;
		P.KnockbackForce = 1200.0f;
		P.Damage = 40.0f;
		P.Radius = 500.0f;
		return FInstancedStruct::Make(P);
	}));

	// Paket B: DoT-Status (Test: Worms.Weapons.Payloads.StatusDoT)
	Builders.Add(TEXT("StatusDoT"), FWormPayloadBuilderDelegate::CreateLambda([]() -> FInstancedStruct
	{
		FWormStatusPayload P;
		P.StatusTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Status.Poison"));
		P.Duration = 3.0f;
		P.TickDamage = 10.0f;
		P.Radius = 300.0f;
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