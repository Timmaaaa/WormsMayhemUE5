#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WormModManagerSubsystem.h"
#include "Weapons/WormWeaponDefinition.h"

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

	UWormModManagerSubsystem* ModManager = TestGameInstance->GetSubsystem<UWormModManagerSubsystem>();
	if (!TestTrue(TEXT("Mod-Manager-Subsystem verfügbar"), ModManager != nullptr))
	{
		TestGameInstance->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Lade Mods (sollte in Initialize bereits passiert sein, aber explizit aufrufen für Test)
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

	TestGameInstance->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING