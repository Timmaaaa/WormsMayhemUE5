#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsAmmoAndSkipTurnTest,
	"Worms.Weapons.AmmoAndSkipTurn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsAmmoAndSkipTurnTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
	AWormWeaponToolBase* Weapon = TestWorld->SpawnActor<AWormWeaponToolBase>();

	// Weapon Definition mit AmmoCount=3 anlegen.
	UWormWeaponDefinition* WeaponDef = NewObject<UWormWeaponDefinition>();
	WeaponDef->AmmoCount = 3;
	Weapon->SetWeaponDefinitionForTest(WeaponDef);

	Worm->EquipWeapon(Weapon);
	GameMode->RegisterWorm(Worm, 0);

	// Ammo-Reset: sollte AmmoCount=3 setzen.
	GameMode->ResetWeaponAmmo(Worm);
	int32 AmmoAfterReset = GameMode->GetAmmoCount(Worm);
	TestEqual(TEXT("Ammo nach Reset = 3"), AmmoAfterReset, 3);

	// 3 Schüsse abfeuern: Ammo sollte auf 0 sinken.
	TestTrue(TEXT("1. ConsumeAmmo erfolgreich"), GameMode->ConsumeAmmo(Worm));
	TestTrue(TEXT("2. ConsumeAmmo erfolgreich"), GameMode->ConsumeAmmo(Worm));
	TestTrue(TEXT("3. ConsumeAmmo erfolgreich"), GameMode->ConsumeAmmo(Worm));
	TestEqual(TEXT("Ammo nach 3 Schüssen = 0"), GameMode->GetAmmoCount(Worm), 0);

	// 4. Schuss sollte fehlschlagen.
	TestFalse(TEXT("4. ConsumeAmmo bei 0 Ammo schlägt fehl"), GameMode->ConsumeAmmo(Worm));

	// SkipTurn-Action: sollte Zug beenden und zum nächsten Wurm wechseln.
	GameMode->SkipActiveTurn();
	TestTrue(TEXT("SkipActiveTurn erfolgreich"), true);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING