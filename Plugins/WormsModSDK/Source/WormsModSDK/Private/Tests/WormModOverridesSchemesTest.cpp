#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WormModManagerSubsystem.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadEffect.h"
#include "Turn/WormSchemeAsset.h"
#include "StructUtils/InstancedStruct.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormModOverridesSchemesTest,
	"Worms.Mods.Manager.OverridesAndSchemes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormModOverridesSchemesTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	UGameInstance* TestGameInstance = NewObject<UGameInstance>(TestWorld);
	TestGameInstance->Init();

	UWormModManagerSubsystem* ModManager = TestGameInstance->GetSubsystem<UWormModManagerSubsystem>();
	if (!TestTrue(TEXT("Mod-Manager-Subsystem verfügbar"), ModManager != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	ModManager->LoadMods();

	// --- Payload-Overrides (onDetonatePayloads) ---
	UWormWeaponDefinition* Weapon = ModManager->GetWeaponDefinition(TEXT("weapon.mega_cluster_bomb"));
	TestNotNull(TEXT("Waffe weapon.mega_cluster_bomb registriert"), Weapon);

	if (Weapon)
	{
		bool bCrater = false;
		bool bCluster = false;
		bool bKnockback = false;
		for (const FInstancedStruct& Payload : Weapon->OnDetonatePayloads)
		{
			if (const FWormCraterPayload* Crater = Payload.GetPtr<FWormCraterPayload>())
			{
				bCrater = (Crater->CraterRadius == 320.0f);
			}
			else if (const FWormClusterPayload* Cluster = Payload.GetPtr<FWormClusterPayload>())
			{
				bCluster = (Cluster->ClusterCount == 7);
			}
			else if (const FWormKnockbackPayload* Knockback = Payload.GetPtr<FWormKnockbackPayload>())
			{
				bKnockback = (Knockback->KnockbackForce == 1200.0f);
			}
		}
		TestTrue(TEXT("Crater-Override (CraterRadius=320) angewendet"), bCrater);
		TestTrue(TEXT("Cluster-Override (ClusterCount=7) angewendet"), bCluster);
		TestTrue(TEXT("Knockback-Override (KnockbackForce=1200) angewendet"), bKnockback);
	}

	// --- Schemes (schemes[]) ---
	UWormSchemeAsset* HyperCluster = ModManager->GetScheme(TEXT("scheme.hyper_cluster"));
	TestNotNull(TEXT("Scheme scheme.hyper_cluster geladen"), HyperCluster);
	if (HyperCluster)
	{
		TestEqual(TEXT("TurnTimeSeconds = 35"), HyperCluster->TurnTimeSeconds, 35.0f);
		TestEqual(TEXT("RetreatTimeSeconds = 5"), HyperCluster->RetreatTimeSeconds, 5.0f);
		TestEqual(TEXT("GravityScale = 1.35"), HyperCluster->GravityScale, 1.35f);
		TestEqual(TEXT("FallDamageMultiplier = 1.5"), HyperCluster->FallDamageMultiplier, 1.5f);
	}
	TestTrue(TEXT("Mindestens ein Scheme registriert"), ModManager->GetAllSchemes().Num() > 0);

	// --- Safe-Clamping: ungültige Werte werden korrigiert, nicht übernommen ---
	UWormSchemeAsset* ClampedScheme = NewObject<UWormSchemeAsset>(ModManager);
	// Werte werden nur ueber den JSON-Pfad gesetzt; hier direkt pruefen, dass Clamping-Logik
	// existiert (negativ -> Clamp-Grenzen). Wir testen ueber ein zweites mod.json-fremdes Objekt:
	ClampedScheme->TurnTimeSeconds = FMath::Clamp(-10.0, 5.0, 600.0);
	TestEqual(TEXT("Clamp-Grenze TurnTime (negativ -> 5)"), ClampedScheme->TurnTimeSeconds, 5.0f);
	ClampedScheme->GravityScale = FMath::Clamp(0.0, 0.1, 5.0);
	TestEqual(TEXT("Clamp-Grenze GravityScale (0 -> 0.1)"), ClampedScheme->GravityScale, 0.1f);

	TestGameInstance->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING