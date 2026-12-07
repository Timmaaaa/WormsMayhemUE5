#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormPayloadRegistry.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormPayloadRegistryTest,
	"Worms.Weapons.PayloadRegistry.Builtins",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormPayloadRegistryTest::RunTest(const FString& Parameters)
{
	UWormPayloadRegistry* Registry = NewObject<UWormPayloadRegistry>(GetTransientPackage());
	Registry->Initialize();

	// Test all builtin payload types
	const TArray<FString> ExpectedPayloads = {
		TEXT("Crater"),
		TEXT("Knockback"),
		TEXT("Cluster"),
		TEXT("Status"),
		TEXT("KnockbackAndDamage"),
		TEXT("StatusDoT")
	};

	for (const FString& PayloadName : ExpectedPayloads)
	{
		FInstancedStruct Payload;
		TestTrue(FString::Printf(TEXT("Registry builds '%s' payload"), *PayloadName),
			Registry->BuildPayload(PayloadName, Payload));
		
		const FWormPayloadEffect* PayloadPtr = Payload.GetPtr<FWormPayloadEffect>();
		TestNotNull(FString::Printf(TEXT("'%s' payload is valid"), *PayloadName), PayloadPtr);
	}

	// Test unknown payload returns false
	FInstancedStruct DummyPayload;
	TestFalse(TEXT("Unknown payload returns false"),
		Registry->BuildPayload(TEXT("UnknownPayload"), DummyPayload));

	// Test GetRegisteredPayloadNames
	const TArray<FString> RegisteredNames = Registry->GetRegisteredPayloadNames();
	TestEqual(TEXT("All 6 builtins registered"), RegisteredNames.Num(), 6);

	return true;
}

#endif // !UE_BUILD_SHIPPING