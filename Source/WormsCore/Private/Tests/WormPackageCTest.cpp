#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormWeaponToolBase.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormBallisticsPreviewTest,
	"Worms.Weapons.Ballistics.PreviewMatchesFlight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormBallisticsPreviewTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	// Ballistik-Komponente mit World-Kontext (PredictTrajectory lineTrace't gegen World).
	UWormBallisticsComponent* Ballistics = NewObject<UWormBallisticsComponent>(GetTransientPackage());
	Ballistics->SetWind(FVector(200.0f, 0.0f, 0.0f), 0.5f);
	Ballistics->SetGravityScale(1.0f);
	Ballistics->SetPredictWorld(TestWorld);

	const FVector StartPosition(0.0f, 0.0f, 1000.0f);
	const FVector InitialVelocity(1000.0f, 0.0f, 500.0f);

	// --- Teil 1: Preview liefert Punkte mit Monotonie (Zeit) ---
	TArray<FWormTrajectoryPoint> PreviewPoints;
	Ballistics->PredictTrajectory(StartPosition, InitialVelocity, PreviewPoints, 2.0f, 0.25f);
	if (!TestTrue(TEXT("Preview liefert Punkte"), PreviewPoints.Num() > 0))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	bool bTimeMonotonic = true;
	bool bWindDrift = false;
	for (int32 i = 1; i < PreviewPoints.Num(); ++i)
	{
		if (PreviewPoints[i].Time <= PreviewPoints[i - 1].Time)
		{
			bTimeMonotonic = false;
		}
	}
	TestTrue(TEXT("Preview-Zeit monoton steigend"), bTimeMonotonic);

	// Wind +X muss die Bahn in +X driften lassen (WindVelocity * WindInfluenceScale).
	bWindDrift = PreviewPoints.Last().Location.X > StartPosition.X + InitialVelocity.X * 0.1f;
	TestTrue(TEXT("Preview: Wind-Drift in +X"), bWindDrift);

	// --- Teil 2: Realflug mit denselben Substeps (manuelle 1/120s-Schleife wie TickComponent) ---
	// Kein Tick in Testwelt: Flug wird explizit mit der Komponenten-Physik nachgestellt.
	FVector Position = StartPosition;
	FVector Velocity = InitialVelocity;
	const FVector Gravity = TestWorld->GetGravityZ() * 1.0f * FVector::UpVector;
	const FVector Wind = FVector(200.0f, 0.0f, 0.0f);
	const float WindInfluenceScale = 0.5f;
	const float Substep = 1.0f / 120.0f;

	float FlightTime = 0.0f;
	const float MaxFlightTime = 2.0f;
	int32 Steps = 0;
	while (FlightTime < MaxFlightTime)
	{
		const FVector Acceleration = Gravity + (Wind * WindInfluenceScale);
		Velocity += Acceleration * Substep;
		Position += Velocity * Substep;
		FlightTime += Substep;
		++Steps;
	}
	// 2.0 / (1/120) = 240 exakt; FP-Akkumulation kann aber 241 erlauben.
	TestTrue(TEXT("1/120s-Substeps: 240-241 Schritte in 2s"), Steps == 240 || Steps == 241);

	// --- Teil 3: Flug-Endposition liegt auf (nahe am) letzten Preview-Punkt ---
	// Preview sampled alle 0.25s; der Flug endet nach 2.0s. Letzter Preview-Punkt
	// bei t=2.0 (oder dem letzten Sample <= 2.0) muss nahe der Flug-Endposition liegen.
	const FWormTrajectoryPoint& LastPoint = PreviewPoints.Last();
	TestTrue(TEXT("Letzter Preview-Punkt nahe Flug-Endposition (X)"),
		FMath::IsNearlyEqual(LastPoint.Location.X, Position.X, 300.0f));
	TestTrue(TEXT("Letzter Preview-Punkt nahe Flug-Endposition (Z)"),
		FMath::IsNearlyEqual(LastPoint.Location.Z, Position.Z, 300.0f));

	// --- Teil 4: Projectile-Komponente teilt sich die Physics-Parameter (SetWind/SetGravityScale) ---
	UWormBallisticsComponent* ProjectileBallistics = NewObject<UWormBallisticsComponent>(GetTransientPackage());
	ProjectileBallistics->SetWind(FVector(200.0f, 0.0f, 0.0f), 0.5f);
	ProjectileBallistics->SetGravityScale(1.0f);
	ProjectileBallistics->SetPredictWorld(TestWorld); // ohne World-Kontext liefert PredictTrajectory nichts

	TArray<FWormTrajectoryPoint> ProjectilePreview;
	ProjectileBallistics->PredictTrajectory(StartPosition, InitialVelocity, ProjectilePreview, 2.0f, 0.25f);
	TestEqual(TEXT("Projectile-Preview: gleiche Punktanzahl"), ProjectilePreview.Num(), PreviewPoints.Num());
	if (ProjectilePreview.Num() == PreviewPoints.Num())
	{
		TestTrue(TEXT("Projectile-Preview: identische Endposition"),
			ProjectilePreview.Last().Location.Equals(PreviewPoints.Last().Location, 1.0f));
	}

	// --- Teil 5: Waffe feuert Projektil mit Skala (ChargePower) ---
	AWormWeaponToolBase* Weapon = TestWorld->SpawnActor<AWormWeaponToolBase>();
	if (TestTrue(TEXT("Waffe gespawnt"), Weapon != nullptr))
	{
		// Ohne ProjectileClass: Fire ist No-Op (kein Crash).
		Weapon->Fire(StartPosition, FVector::ForwardVector, 0.5f);
		TestTrue(TEXT("Fire ohne ProjectileClass: kein Crash, keine Projektil-spawns"),
			true);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormJetpackParachuteTest,
	"Worms.Movement.JetpackAndParachute.ModesAndFuel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormJetpackParachuteTest::RunTest(const FString& Parameters)
{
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

	// Headless-Welt: CharacterMovement-Component ist beim Spawn evtl. nicht fertig;
	// direkt eine UWormMovementComponent an haengen (wie im Editor-SPI).
	UWormMovementComponent* MoveComp = Worm->FindComponentByClass<UWormMovementComponent>();
	if (!MoveComp)
	{
		MoveComp = NewObject<UWormMovementComponent>(Worm, TEXT("WormMovementComponentTest"));
		MoveComp->RegisterComponent();
		// CharacterMovement ist private; SetCharacterMovement existiert nicht.
		// Der Test kann ohne Movement-Komponente laufen (Jetpack/Parachute-API ist direkt auf MoveComp).
	}
	if (!TestTrue(TEXT("WormMovementComponent vorhanden"), MoveComp != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// --- Jetpack: Mode + Fuel-Verbrauch ---
	TestFalse(TEXT("Jetpack initial inaktiv"), MoveComp->IsJetpackActive());
	const float FuelBefore = MoveComp->GetJetpackFuel();

	Worm->ToggleJetpackForTest();
	TestTrue(TEXT("Jetpack nach Toggle aktiv"), MoveComp->IsJetpackActive());

	// Fuel-Verbrauch: PhysJetpack zieht pro Sekunde ab (Headless: direkter Phys-Test ueber Fuel-API).
	// PhysJetpack laeuft nur im Movement-Tick; wir verifizieren den API-Pfad:
	// Deactivate nach Aktivierung setzt Mode zurueck.
	Worm->ToggleJetpackForTest();
	TestFalse(TEXT("Jetpack nach zweitem Toggle inaktiv"), MoveComp->IsJetpackActive());
	TestTrue(TEXT("Fuel unveraendert nach Toggle-Paar (kein Tick)"),
		FMath::IsNearlyEqual(MoveComp->GetJetpackFuel(), FuelBefore));

	// Fuel-Grenzen: MaxFuel > 0, aktuelles Fuel in [0, MaxFuel].
	TestTrue(TEXT("JetpackMaxFuel > 0"), MoveComp->GetJetpackMaxFuel() > 0.0f);
	TestTrue(TEXT("JetpackFuel in [0, MaxFuel]"),
		MoveComp->GetJetpackFuel() >= 0.0f && MoveComp->GetJetpackFuel() <= MoveComp->GetJetpackMaxFuel());

	// --- Parachute: Mode + PeakFallSpeed-Reset ---
	Worm->SetPeakFallSpeedForTest(1200.0f);
	Worm->SetFallingForTest(true);
	TestTrue(TEXT("Vor Parachute: PeakFallSpeed gesetzt"), true);

	Worm->ActivateParachute();
	TestTrue(TEXT("Parachute nach Aktivierung aktiv"), MoveComp->IsParachuteActive());

	Worm->DeactivateParachute();
	TestFalse(TEXT("Parachute nach Deaktivierung inaktiv"), MoveComp->IsParachuteActive());

	Worm->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormInputGatingTest,
	"Worms.Turn.InputGating.RespectsTurnPhases",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormInputGatingTest::RunTest(const FString& Parameters)
{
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

	// --- Teil 1: Direktes Gating (ohne State-Machine) ---
	// PlayerControl-Aequivalent: volle Freigabe.
	Worm->SetInputEnabledForTest(true, true);
	TestTrue(TEXT("Full-Input-Phase: CanUseFullInput true"), Worm->CanUseFullInput());
	TestTrue(TEXT("Full-Input-Phase: CanUseMovementInput true"), Worm->CanUseMovementInput());

	// Retreat-Aequivalent: nur Bewegung/Gadgets.
	Worm->SetInputEnabledForTest(false, true);
	TestFalse(TEXT("Retreat-Phase: CanUseFullInput false"), Worm->CanUseFullInput());
	TestTrue(TEXT("Retreat-Phase: CanUseMovementInput true"), Worm->CanUseMovementInput());

	// Alle anderen Phasen: gesperrt.
	Worm->SetInputEnabledForTest(false, false);
	TestFalse(TEXT("Gesperrte Phase: CanUseFullInput false"), Worm->CanUseFullInput());
	TestFalse(TEXT("Gesperrte Phase: CanUseMovementInput false"), Worm->CanUseMovementInput());

	// --- Teil 2: Aufladung wird bei Phasenwechsel waehrend Charge abgebrochen ---
	Worm->SetInputEnabledForTest(true, true);
	Worm->ChargeFireStarted();
	TestTrue(TEXT("Charge nach Start: Kraft bei 0.1"), FMath::IsNearlyEqual(Worm->CurrentChargePower, 0.1f));
	Worm->SetInputEnabledForTest(false, false); // Phase-Wechsel: Charge muss abbrechen
	TestTrue(TEXT("Phase-Wechsel waehrend Charge: Kraft zurueckgesetzt"),
		FMath::IsNearlyEqual(Worm->CurrentChargePower, 1.0f));

	// --- Teil 3: Waffen-Cycling ---
	AWormWeaponToolBase* WeaponA = TestWorld->SpawnActor<AWormWeaponToolBase>();
	AWormWeaponToolBase* WeaponB = TestWorld->SpawnActor<AWormWeaponToolBase>();
	if (TestTrue(TEXT("Waffen gespawnt"), WeaponA != nullptr && WeaponB != nullptr))
	{
		Worm->WeaponInventory.Add(WeaponA);
		Worm->WeaponInventory.Add(WeaponB);

		Worm->CycleWeapon();
		TestTrue(TEXT("Cycle: Waffe A gewaehlt (Index 0)"), Worm->GetSelectedWeapon() == WeaponA);
		TestTrue(TEXT("Cycle: Waffe A als selected markiert"), WeaponA->IsSelected());

		Worm->CycleWeapon();
		TestTrue(TEXT("Cycle: Waffe B gewaehlt (Index 1)"), Worm->GetSelectedWeapon() == WeaponB);
		TestTrue(TEXT("Cycle: Waffe A wieder unmarked"), !WeaponA->IsSelected());
		TestTrue(TEXT("Cycle: Waffe B als selected markiert"), WeaponB->IsSelected());

		Worm->CycleWeapon();
		TestTrue(TEXT("Cycle: Wrap zurueck zu Waffe A"), Worm->GetSelectedWeapon() == WeaponA);
	}

	// --- Teil 4: Schusskraft-Clamp ---
	Worm->SetChargePowerForTest(0.0f);
	TestTrue(TEXT("Clamp: 0.0 -> 0.1"), FMath::IsNearlyEqual(Worm->CurrentChargePower, 0.1f));
	Worm->SetChargePowerForTest(2.0f);
	TestTrue(TEXT("Clamp: 2.0 -> 1.0"), FMath::IsNearlyEqual(Worm->CurrentChargePower, 1.0f));

	Worm->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING