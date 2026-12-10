#include "Progression/WormProgressionSubsystem.h"
#include "Progression/WormPerkAsset.h"
#include "Progression/WormCosmeticAsset.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Movement/WormCharacter.h"
#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

#if !UE_BUILD_SHIPPING

namespace
{
	// UGameInstanceSubsystem verlangt gueltigen Outer (ClassWithin = GameInstance).
	// NewObject ohne Outer loest ein Ensure + Automation-Fail aus.
	UWormProgressionSubsystem* CreateTestProgression()
	{
		UGameInstance* TestGameInstance = NewObject<UGameInstance>();
		return NewObject<UWormProgressionSubsystem>(TestGameInstance);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProgressionXPTest,
	"Worms.Progression.XPAndRank",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProgressionXPTest::RunTest(const FString& Parameters)
{
	UWormProgressionSubsystem* Progression = CreateTestProgression();
	if (!TestTrue(TEXT("Progression-Subsystem erzeugt"), Progression != nullptr))
	{
		return false;
	}

	// Initial: Rang 0, 0 XP, 0 Währung.
	TestEqual(TEXT("Initial: XP = 0"), Progression->GetXP(), 0);
	TestEqual(TEXT("Initial: Rang = 0"), Progression->GetRank(), 0);
	TestEqual(TEXT("Initial: Währung = 0"), Progression->GetCurrency(), 0);

	// XP hinzufügen.
	Progression->AddXP(100);
	TestEqual(TEXT("Nach +100 XP: XP = 100"), Progression->GetXP(), 100);
	TestEqual(TEXT("Nach +100 XP: Rang = 1"), Progression->GetRank(), 1);

	// Mehr XP für höheren Rang.
	Progression->AddXP(200); // Gesamt: 300 XP.
	TestEqual(TEXT("Nach +200 XP: XP = 300"), Progression->GetXP(), 300);
	TestEqual(TEXT("Nach +200 XP: Rang = 2"), Progression->GetRank(), 2);

	// Rang-Name prüfen.
	TestEqual(TEXT("Rang 2: Name = 'Corporal'"), Progression->GetRankName(), FString(TEXT("Corporal")));

	// XP für nächsten Rang.
	TestTrue(TEXT("XP für nächsten Rang > 0"), Progression->GetXPForNextRank() > 0);

	// Währung hinzufügen.
	Progression->AddCurrency(500);
	TestEqual(TEXT("Nach +500 Währung: Währung = 500"), Progression->GetCurrency(), 500);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProgressionPerkTest,
	"Worms.Progression.PerkUnlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProgressionPerkTest::RunTest(const FString& Parameters)
{
	UWormProgressionSubsystem* Progression = CreateTestProgression();
	if (!TestTrue(TEXT("Progression-Subsystem erzeugt"), Progression != nullptr))
	{
		return false;
	}

	// Perk-Asset erstellen.
	UWormPerkAsset* TestPerk = NewObject<UWormPerkAsset>();
	TestPerk->PerkId = TEXT("Featherweight");
	TestPerk->DisplayName = TEXT("Featherweight");
	TestPerk->Description = TEXT("50% weniger Fallschaden");
	TestPerk->UnlockCost = 100;
	TestPerk->RequiredRank = 1;
	TestPerk->FallDamageReduction = 0.5f;

	// Initial: Perk nicht freigeschaltet.
	TestFalse(TEXT("Perk initial nicht freigeschaltet"), Progression->IsPerkUnlocked(TEXT("Featherweight")));

	// Nicht genug Währung.
	TestFalse(TEXT("Perk nicht freischaltbar ohne Währung"), Progression->UnlockPerk(TestPerk));

	// Währung hinzufügen.
	Progression->AddCurrency(150);

	// Rang zu niedrig.
	TestFalse(TEXT("Perk nicht freischaltbar ohne Rang"), Progression->UnlockPerk(TestPerk));

	// Rang erhöhen.
	Progression->AddXP(100); // Rang 1.

	// Jetzt freischaltbar.
	TestTrue(TEXT("Perk freigeschaltet"), Progression->UnlockPerk(TestPerk));
	TestTrue(TEXT("Perk jetzt freigeschaltet"), Progression->IsPerkUnlocked(TEXT("Featherweight")));
	TestEqual(TEXT("Währung nach Freischaltung: 50"), Progression->GetCurrency(), 50);

	// Perk ausrüsten.
	TestTrue(TEXT("Perk ausgerüstet"), Progression->EquipPerk(TestPerk));
	TestEqual(TEXT("Ausgerüsteter Perk = Featherweight"), Progression->GetEquippedPerk()->PerkId, FString(TEXT("Featherweight")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProgressionCosmeticTest,
	"Worms.Progression.CosmeticUnlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProgressionCosmeticTest::RunTest(const FString& Parameters)
{
	UWormProgressionSubsystem* Progression = CreateTestProgression();
	if (!TestTrue(TEXT("Progression-Subsystem erzeugt"), Progression != nullptr))
	{
		return false;
	}

	// Cosmetic-Asset erstellen.
	UWormCosmeticAsset* TestCosmetic = NewObject<UWormCosmeticAsset>();
	TestCosmetic->CosmeticId = TEXT("VikingHelmet");
	TestCosmetic->DisplayName = TEXT("Wikingerhelm");
	TestCosmetic->Description = TEXT("Ein klassischer Wikingerhelm");
	TestCosmetic->UnlockCost = 50;
	TestCosmetic->RequiredRank = 1;
	TestCosmetic->CosmeticType = EWormCosmeticType::Hat;

	// Initial: Cosmetic nicht freigeschaltet.
	TestFalse(TEXT("Cosmetic initial nicht freigeschaltet"), Progression->IsCosmeticUnlocked(TEXT("VikingHelmet")));

	// Währung hinzufügen.
	Progression->AddCurrency(100);
	Progression->AddXP(100); // Rang 1.

	// Jetzt freischaltbar.
	TestTrue(TEXT("Cosmetic freigeschaltet"), Progression->UnlockCosmetic(TestCosmetic));
	TestTrue(TEXT("Cosmetic jetzt freigeschaltet"), Progression->IsCosmeticUnlocked(TEXT("VikingHelmet")));
	TestEqual(TEXT("Währung nach Freischaltung: 50"), Progression->GetCurrency(), 50);

	// Cosmetic ausrüsten.
	TestTrue(TEXT("Cosmetic ausgerüstet"), Progression->EquipCosmetic(TestCosmetic));
	TestEqual(TEXT("Ausgerüstetes Cosmetic = VikingHelmet"), Progression->GetEquippedCosmetic()->CosmeticId, FString(TEXT("VikingHelmet")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProgressionWeaponUnlockTest,
	"Worms.Progression.WeaponUnlock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProgressionWeaponUnlockTest::RunTest(const FString& Parameters)
{
	UWormProgressionSubsystem* Progression = CreateTestProgression();
	if (!TestTrue(TEXT("Progression-Subsystem erzeugt"), Progression != nullptr))
	{
		return false;
	}

	// Waffe-Asset erstellen.
	UWormWeaponDefinition* TestWeapon = NewObject<UWormWeaponDefinition>();
	TestWeapon->UnlockCost = 200;
	TestWeapon->RequiredRank = 2;
	TestWeapon->ClusterSplitterBonus = 1.5f;
	TestWeapon->CraterRadiusBonus = 1.2f;

	// Initial: Waffe nicht freigeschaltet.
	TestFalse(TEXT("Waffe initial nicht freigeschaltet"), Progression->IsWeaponUnlocked(TestWeapon));

	// Waffe mit UnlockCost == 0 ist sofort verfügbar.
	UWormWeaponDefinition* FreeWeapon = NewObject<UWormWeaponDefinition>();
	FreeWeapon->UnlockCost = 0;
	TestTrue(TEXT("Waffe mit UnlockCost=0 sofort verfügbar"), Progression->IsWeaponUnlocked(FreeWeapon));

	// Währung hinzufügen (nicht genug für 200).
	Progression->AddCurrency(100);
	TestFalse(TEXT("Waffe nicht freischaltbar ohne genug Währung"), Progression->UnlockWeapon(TestWeapon));

	// Rang zu niedrig (Rank 0, RequiredRank 2).
	Progression->AddCurrency(200); // Gesamt: 300.
	TestFalse(TEXT("Waffe nicht freischaltbar ohne Rang"), Progression->UnlockWeapon(TestWeapon));

	// Rang erhöhen (300 XP = Rang 2).
	Progression->AddXP(300);

	// Jetzt freischaltbar.
	TestTrue(TEXT("Waffe freigeschaltet"), Progression->UnlockWeapon(TestWeapon));
	TestTrue(TEXT("Waffe jetzt freigeschaltet"), Progression->IsWeaponUnlocked(TestWeapon));
	TestEqual(TEXT("Währung nach Freischaltung: 100"), Progression->GetCurrency(), 100);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormProgressionPerkEffectsTest,
	"Worms.Progression.PerkEffects",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormProgressionPerkEffectsTest::RunTest(const FString& Parameters)
{
	// Wurm-Charakter erstellen (braucht World für SpawnActor).
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Perk-Asset erstellen: Heavyweight (+25 MaxHP, -35% Knockback).
	UWormPerkAsset* HeavyweightPerk = NewObject<UWormPerkAsset>();
	HeavyweightPerk->PerkId = TEXT("Heavyweight");
	HeavyweightPerk->DisplayName = TEXT("Heavyweight");
	HeavyweightPerk->MaxHPBonus = 25;
	HeavyweightPerk->KnockbackReduction = 0.35f;

	// Initial: MaxHealth = 100.
	TestEqual(TEXT("Initial: MaxHealth = 100"), Worm->MaxHealth, 100.0f);

	// Perk anwenden.
	Worm->ApplyPerkEffects(HeavyweightPerk);

	// MaxHealth sollte jetzt 125 sein.
	TestEqual(TEXT("Nach Heavyweight-Perk: MaxHealth = 125"), Worm->MaxHealth, 125.0f);

	// Health sollte auch um 25 geheilt sein (capped bei MaxHealth).
	TestEqual(TEXT("Health nach Perk: 125 (geheilt)"), Worm->Health, 125.0f);

	// Zweites Perk: Featherweight (-50% FallDamage).
	UWormPerkAsset* FeatherweightPerk = NewObject<UWormPerkAsset>();
	FeatherweightPerk->PerkId = TEXT("Featherweight");
	FeatherweightPerk->DisplayName = TEXT("Featherweight");
	FeatherweightPerk->FallDamageReduction = 0.5f;

	float FallDmgBefore = Worm->FallDamageMultiplier;
	Worm->ApplyPerkEffects(FeatherweightPerk);
	float FallDmgAfter = Worm->FallDamageMultiplier;

	TestTrue(TEXT("FallDamage reduziert nach Featherweight"), FallDmgAfter < FallDmgBefore);
	TestEqual(TEXT("FallDamage genau halbiert"), FallDmgAfter, FallDmgBefore * 0.5f);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING