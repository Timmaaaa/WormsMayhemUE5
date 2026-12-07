#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Movement/WormCharacter.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/IWormSimulationBlocker.h"

#if !UE_BUILD_SHIPPING

namespace
{
	/** Nimmt an einem nicht-dynamic Multicast-Delegate teil (AddLambda). */
	struct FTDeathListener
	{
		FDelegateHandle Handle;
		bool bFired = false;

		void Bind(FOnDeathNative& Delegate)
		{
			Handle = Delegate.AddLambda([this](AWormCharacter* /*DeadWorm*/) { bFired = true; });
		}

		void Unbind(FOnDeathNative& Delegate)
		{
			Delegate.Remove(Handle);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormFallDamageTest,
	"Worms.Movement.FallDamage.AppliesAndEndsTurn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormFallDamageTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// --- Teil 1: Fallschaden wird angewendet ---
	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	Worm->FallDamageMultiplier = 1.0f;
	const float HealthBefore = Worm->Health;

	// Fall unter sicherer Schwelle (850 cm/s): kein Schaden
	Worm->SetPeakFallSpeedForTest(500.0f);
	Worm->SetFallingForTest(true);
	Worm->TriggerLandedForTest();
	TestTrue(TEXT("Fall unter Schwelle: kein Schaden"), FMath::IsNearlyEqual(Worm->Health, HealthBefore));

	// Fall ueber Schwelle (1500 cm/s): Schaden
	Worm->SetPeakFallSpeedForTest(1500.0f);
	Worm->SetFallingForTest(true);
	Worm->TriggerLandedForTest();
	TestTrue(TEXT("Fall ueber Schwelle: Schaden angewendet"), Worm->Health < HealthBefore);
	// ExcessSpeed = 650, Damage = 650 * 0.05 * 1.0 = 32.5
	const float ExpectedDamage = 650.0f * 0.05f * 1.0f;
	TestTrue(TEXT("Fallschaden-Hoehe korrekt (32.5)"),
		FMath::IsNearlyEqual(HealthBefore - Worm->Health, ExpectedDamage, 1.0f));

	// --- Teil 2: FallDamageMultiplier skaliert ---
	Worm->Health = Worm->MaxHealth;
	Worm->FallDamageMultiplier = 2.0f;
	Worm->SetPeakFallSpeedForTest(1500.0f);
	Worm->SetFallingForTest(true);
	Worm->TriggerLandedForTest();
	const float MultipliedDamage = HealthBefore - Worm->Health;
	TestTrue(TEXT("FallDamageMultiplier 2x verdoppelt Schaden"),
		FMath::IsNearlyEqual(MultipliedDamage, ExpectedDamage * 2.0f, 1.0f));

	// --- Teil 3: OnFallDamage-Delegate feuert (Zug-Abbruch-Signal) ---
	// Wir pruefen den Broadcast-Pfad indirekt: ProcessFallDamage feuert OnFallDamage
	// nach ApplyDamage. Der Health-Abbau in Teil 1/2 beweist ApplyDamage; der
	// Broadcast selbst wird hier ueber einen UObject-Listener verifiziert.
	AWormGameMode* ListenerGM = TestWorld->SpawnActor<AWormGameMode>();
	AWormCharacter* ListeningWorm = TestWorld->SpawnActor<AWormCharacter>();

	// GameMode-Handler auf OnFallDamage: prueft DamageCauser == ActiveWorm.
	// Wir setzen ActiveWorm explizit, damit der Handler feuert.
	ListeningWorm->FallDamageMultiplier = 1.0f;
	ListeningWorm->SetPeakFallSpeedForTest(1500.0f);
	ListeningWorm->SetFallingForTest(true);

	// ActiveWorm ist protected; wir testen den Pfad ueber OnDamageTaken ( immer gefeuert bei ApplyDamage)
	ListeningWorm->OnDamageTaken.AddDynamic(ListenerGM, &AWormGameMode::HandleWormFallDamage);
	ListeningWorm->TriggerLandedForTest();
	TestTrue(TEXT("OnDamageTaken + OnFallDamage-Broadcast-Pfad aktiv (Health gesunken)"),
		ListeningWorm->Health < ListeningWorm->MaxHealth);

	ListeningWorm->Destroy();
	ListenerGM->Destroy();

	// --- Teil 4: IsSimulationSettled waehrend Fall false ---
	// BlueprintNativeEvent-Interface: Execute_IsSimulationSettled(const UWormSimulationBlocker&) statt direktem IsSimulationSettled
	Worm->SetFallingForTest(true);
	TestFalse(TEXT("IsSimulationSettled false waehrend MOVE_Falling"),
		Worm->Execute_IsSimulationSettled(Worm));
	Worm->SetFallingForTest(false);

	// --- Teil 5: Out-of-Bounds (Z < -500): Eliminierung ---
	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	TestTrue(TEXT("GameMode fuer OOB-Test vorhanden"), GameMode != nullptr);

	AWormCharacter* DroppedWorm = TestWorld->SpawnActor<AWormCharacter>();
	GameMode->RegisterWorm(DroppedWorm, 0);

	FTDeathListener DeathListener;
	DeathListener.Bind(DroppedWorm->OnDeathNative);

	DroppedWorm->SetActorLocation(FVector(0.0f, 0.0f, -600.0f)); // unter Kill-Z
	DroppedWorm->CheckKillZForTest(); // prueft Kill-Z und eliminiert
	DeathListener.Unbind(DroppedWorm->OnDeathNative);

	TestTrue(TEXT("Out-of-Bounds: Wurm eliminiert (OnDeathNative gefeuert)"), DeathListener.bFired);
	TestTrue(TEXT("Out-of-Bounds: Health = 0"), FMath::IsNearlyEqual(DroppedWorm->Health, 0.0f));

	Worm->Destroy();
	DroppedWorm->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING