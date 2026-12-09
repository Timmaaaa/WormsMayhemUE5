#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "World/WormCratePickup.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsCrateDropPickupTest,
	"Worms.World.CrateDropPickup",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsCrateDropPickupTest::RunTest(const FString& Parameters)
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
	Worm->Health = 50.0f; // Unter MaxHealth damit Heal sichtbar wirkt.
	GameMode->RegisterWorm(Worm, 0);

	// Crate spawnen.
	GameMode->SpawnCrateForCurrentTurn();

	const TArray<AWormCratePickup*>& ActiveCrates = GameMode->GetActiveCrates();
	TestEqual(TEXT("Nach SpawnCrateForCurrentTurn: 1 Crate aktiv"), ActiveCrates.Num(), 1);

	if (ActiveCrates.Num() > 0)
	{
		AWormCratePickup* Crate = ActiveCrates[0];
		TestNotNull(TEXT("Crate nicht nullptr"), Crate);
		TestTrue(TEXT("Crate initial fallend (IsFalling)"), Crate->IsFalling());
		TestFalse(TEXT("Crate nicht settled (IWormSimulationBlocker)"), Crate->IsSimulationSettled_Implementation());

		// Crate einsammeln: Health-Regen.
		float HealthBefore = Worm->Health;
		Crate->Collect(Worm);
		float HealthAfter = Worm->Health;

		TestTrue(TEXT("Health nach Crate-Einsammeln gestiegen"), HealthAfter > HealthBefore);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING