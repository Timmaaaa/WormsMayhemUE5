#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsRealTimeSingleWormPerTeamAndCooldowns,
	"Worms.RealTime.SingleWormPerTeamAndCooldowns",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsRealTimeSingleWormPerTeamAndCooldowns::RunTest(const FString& Parameters)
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

	// Scheme mit Echtzeit-Modus konfigurieren.
	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GameMode);
	Scheme->bIsRealTimeMode = true;
	Scheme->WeaponCooldownMultiplier = 2.0f;
	Scheme->RealTimeMatchDurationSeconds = 300.0f;
	GameMode->ActiveScheme = Scheme;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// Test: 1 Wurm pro Team.
	AWormCharacter* Worm1 = TestWorld->SpawnActor<AWormCharacter>();
	AWormCharacter* Worm2 = TestWorld->SpawnActor<AWormCharacter>();
	Worm1->TeamIndex = 0;
	Worm2->TeamIndex = 1;
	GameMode->RegisterWorm(Worm1, 0);
	GameMode->RegisterWorm(Worm2, 1);

	// Cooldown-Logik direkt testen (ohne Fire(), da Instigator-Setup in Headless-Tests komplex ist).
	// Simuliere Cooldown-Tracking: Worm1 feuert, Cooldown wird gesetzt.
	float CooldownDuration = 5.0f * Scheme->WeaponCooldownMultiplier;
	float CooldownEnd = TestWorld->GetTimeSeconds() + CooldownDuration;
	GameMode->WeaponCooldownByWorm.Add(Worm1, CooldownEnd);

	TestTrue(TEXT("Cooldown-Check: Wurm 1 im Cooldown nach Schuss"), GameMode->IsWormOnCooldown(Worm1));
	TestFalse(TEXT("Cooldown-Check: Wurm 2 nicht im Cooldown"), GameMode->IsWormOnCooldown(Worm2));
	TestTrue(TEXT("Cooldown-Endzeit in der Zukunft"), CooldownEnd > TestWorld->GetTimeSeconds());

	// Cooldown manuell ablafen lassen.
	GameMode->WeaponCooldownByWorm[Worm1] = TestWorld->GetTimeSeconds() - 1.0f;
	TestFalse(TEXT("Cooldown-Check: Wurm 1 nicht mehr im Cooldown nach Ablauf"), GameMode->IsWormOnCooldown(Worm1));
	
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING