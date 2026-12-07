#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WormModManagerSubsystem.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadEffect.h"
#include "Turn/WormSchemeAsset.h"
#include "StructUtils/InstancedStruct.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormModLoadingTest,
	"Worms.Mods.Manager.LoadsExampleMod",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormModLoadingTest::RunTest(const FString& Parameters)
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

	// Initialize wurde durch Init() bereits aufgerufen; LoadMods erneut fuer expliziten Test-Pfad
	ModManager->LoadMods();

	// Teste dass ExampleCommunityMod-Weapon registriert wurde
	UWormWeaponDefinition* MegaClusterBomb = ModManager->GetWeaponDefinition(TEXT("weapon.mega_cluster_bomb"));
	TestNotNull(TEXT("Mega Cluster Bomb aus ExampleCommunityMod geladen"), MegaClusterBomb);

	if (MegaClusterBomb)
	{
		TestTrue(TEXT("DisplayName gesetzt"), !MegaClusterBomb->DisplayName.IsEmpty());
		TestTrue(TEXT("WindInfluence > 0"), MegaClusterBomb->WindInfluence > 0.0f);
	}

	// Teste GetAllWeaponDefinitions
	const TArray<UWormWeaponDefinition*> AllWeapons = ModManager->GetAllWeaponDefinitions();
	TestTrue(TEXT("Mindestens eine Waffe registriert"), AllWeapons.Num() > 0);

	// Payload-Overrides: Registry-Builder + JSON-Override angewendet
	bool bCraterOverridden = false;
	bool bClusterOverridden = false;
	for (const FInstancedStruct& Payload : MegaClusterBomb->OnDetonatePayloads)
	{
		if (const FWormCraterPayload* Crater = Payload.GetPtr<FWormCraterPayload>())
		{
			bCraterOverridden = (Crater->CraterRadius == 320.0f);
		}
		else if (const FWormClusterPayload* Cluster = Payload.GetPtr<FWormClusterPayload>())
		{
			bClusterOverridden = (Cluster->ClusterCount == 7);
		}
	}
	TestTrue(TEXT("Crater-Payload-Override (CraterRadius=320) angewendet"), bCraterOverridden);
	TestTrue(TEXT("Cluster-Payload-Override (ClusterCount=7) angewendet"), bClusterOverridden);

	// Schemes aus mod.json
	UWormSchemeAsset* HyperCluster = ModManager->GetScheme(TEXT("scheme.hyper_cluster"));
	TestNotNull(TEXT("Scheme scheme.hyper_cluster geladen"), HyperCluster);
	if (HyperCluster)
	{
		TestEqual(TEXT("TurnTimeSeconds aus mod.json"), HyperCluster->TurnTimeSeconds, 35.0f);
		TestEqual(TEXT("RetreatTimeSeconds aus mod.json"), HyperCluster->RetreatTimeSeconds, 5.0f);
		TestEqual(TEXT("GravityScale aus mod.json"), HyperCluster->GravityScale, 1.35f);
	}
	TestTrue(TEXT("Mindestens ein Scheme registriert"), ModManager->GetAllSchemes().Num() > 0);

	TestGameInstance->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING