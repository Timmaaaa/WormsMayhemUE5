#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormPayloadRegistry.h"
#include "Weapons/WormWeaponDefinition.h"

#if !UE_BUILD_SHIPPING

namespace
{
	/** Liest eine Weapon-DA aus /Game/Weapons (headless, Editor-Kontext). */
	UWormWeaponDefinition* LoadWeaponDa(const TCHAR* BaseName)
	{
		const FSoftObjectPath AssetPath(FString::Printf(TEXT("/Game/Weapons/%s.%s"), BaseName, BaseName));
		return Cast<UWormWeaponDefinition>(AssetPath.TryLoad());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormWeaponPayloadPopulationTest,
	"Worms.Weapons.PayloadPopulation.EnsureDefaultPayload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormWeaponPayloadPopulationTest::RunTest(const FString& Parameters)
{
	UWormPayloadRegistry* Registry = NewObject<UWormPayloadRegistry>(GetTransientPackage());
	Registry->Initialize();

	// --- Known builder name populates exactly one payload ---
	UWormWeaponDefinition* Definition = NewObject<UWormWeaponDefinition>(GetTransientPackage());
	Definition->DefaultPayloadName = TEXT("Crater");
	Definition->EnsureDefaultPayload(*Registry);
	TestEqual(TEXT("Crater-Payload added"), Definition->OnDetonatePayloads.Num(), 1);
	TestNotNull(TEXT("Payload is a FWormCraterPayload"),
		Definition->OnDetonatePayloads[0].GetPtr<FWormCraterPayload>());

	// --- Idempotent: second call does not duplicate ---
	Definition->EnsureDefaultPayload(*Registry);
	TestEqual(TEXT("Second call is a no-op"), Definition->OnDetonatePayloads.Num(), 1);

	// --- Existing payloads are preserved (Mod-Overrides bleiben erhalten) ---
	UWormWeaponDefinition* WithOverride = NewObject<UWormWeaponDefinition>(GetTransientPackage());
	WithOverride->DefaultPayloadName = TEXT("Knockback");
	FInstancedStruct OverridePayload;
	Registry->BuildPayload(TEXT("KnockbackAndDamage"), OverridePayload);
	WithOverride->OnDetonatePayloads.Add(OverridePayload);
	WithOverride->EnsureDefaultPayload(*Registry);
	TestEqual(TEXT("Existing payload blocks default population"), WithOverride->OnDetonatePayloads.Num(), 1);
	TestNotNull(TEXT("Override payload kept"),
		WithOverride->OnDetonatePayloads[0].GetPtr<FWormKnockbackPayload>());

	// --- Empty / unknown names are skipped without crashing ---
	UWormWeaponDefinition* NoName = NewObject<UWormWeaponDefinition>(GetTransientPackage());
	NoName->EnsureDefaultPayload(*Registry);
	TestEqual(TEXT("Empty DefaultPayloadName: no payload"), NoName->OnDetonatePayloads.Num(), 0);

	UWormWeaponDefinition* UnknownName = NewObject<UWormWeaponDefinition>(GetTransientPackage());
	UnknownName->DefaultPayloadName = TEXT("DoesNotExist");
	UnknownName->EnsureDefaultPayload(*Registry);
	TestEqual(TEXT("Unknown builder name: no payload"), UnknownName->OnDetonatePayloads.Num(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormGameModeWeaponPayloadPopulationTest,
	"Worms.Weapons.PayloadPopulation.GameModePopulatesWeaponDAs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormGameModeWeaponPayloadPopulationTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode gespawnt"), GameMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);
	TestNotNull(TEXT("PayloadRegistry in InitGame erzeugt"), GameMode->GetPayloadRegistry());

	GameMode->PopulateWeaponPayloads();

	// --- Every built-in weapon DA must end up with its runtime payload ---
	struct FExpectedWeapon
	{
		const TCHAR* Name;
		bool bIsCrater;
		bool bIsKnockback;
		bool bIsCluster;
		bool bIsStatus;
	};

	const TArray<FExpectedWeapon> ExpectedWeapons = {
		{ TEXT("DA_Weapon_Bazooka"),      true,  false, false, false },
		{ TEXT("DA_Weapon_Rocket"),       true,  false, false, false },
		{ TEXT("DA_Weapon_Grenade"),      true,  false, false, false },
		{ TEXT("DA_Weapon_Bouncer"),      false, true,  false, false },
		{ TEXT("DA_Weapon_Mine"),         false, true,  false, false },
		{ TEXT("DA_Weapon_ClusterBomb"),  false, false, true,  false },
		{ TEXT("DA_Weapon_Frag"),         false, false, true,  false },
		{ TEXT("DA_Weapon_Flame"),        false, false, false, true  },
	};

	for (const FExpectedWeapon& Expected : ExpectedWeapons)
	{
		UWormWeaponDefinition* Definition = LoadWeaponDa(Expected.Name);
		if (!TestNotNull(FString::Printf(TEXT("%s geladen"), Expected.Name), Definition))
		{
			continue;
		}

		if (!TestTrue(FString::Printf(TEXT("%s: DefaultPayloadName gesetzt"), Expected.Name),
			!Definition->DefaultPayloadName.IsEmpty()))
		{
			continue;
		}

		TestTrue(FString::Printf(TEXT("%s: Runtime-Payload vorhanden"), Expected.Name),
			Definition->OnDetonatePayloads.Num() > 0);

		bool bPayloadTypeMatches = false;
		for (const FInstancedStruct& Payload : Definition->OnDetonatePayloads)
		{
			if (Expected.bIsCrater && Payload.GetPtr<FWormCraterPayload>())
			{
				bPayloadTypeMatches = true;
			}
			else if (Expected.bIsKnockback && Payload.GetPtr<FWormKnockbackPayload>())
			{
				bPayloadTypeMatches = true;
			}
			else if (Expected.bIsCluster && Payload.GetPtr<FWormClusterPayload>())
			{
				bPayloadTypeMatches = true;
			}
			else if (Expected.bIsStatus && Payload.GetPtr<FWormStatusPayload>())
			{
				bPayloadTypeMatches = true;
			}
		}
		TestTrue(FString::Printf(TEXT("%s: Payload-Typ passt zum Mapping"), Expected.Name),
			bPayloadTypeMatches);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING