#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormPayloadRegistry.h"
#include "GameFramework/CharacterMovementComponent.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormKnockbackAndDamageTest,
	"Worms.Weapons.Payloads.KnockbackAndDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormKnockbackAndDamageTest::RunTest(const FString& Parameters)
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

	// Wurm in Naehe des Explosionszentrums platzieren (kein Boden in Testwelt: MOVE_Falling ok)
	const FVector ImpactPoint(0.0f, 0.0f, 0.0f);
	const FVector WormPosition(150.0f, 0.0f, 0.0f);
	Worm->SetActorLocation(WormPosition);

	const float HealthBefore = Worm->Health;

	FWormKnockbackPayload Knockback;
	Knockback.KnockbackForce = 1000.0f;
	Knockback.Damage = 30.0f;
	Knockback.Radius = 400.0f;
	// Instigator = Wurm: liefert World-Kontext fuer TActorIterator (Headless-Test hat kein Projectile)
	Knockback.Execute(ImpactPoint, Worm);

	// 1. Radialer Schaden angewendet
	TestTrue(TEXT("Schaden angewendet: HP gesunken"), Worm->Health < HealthBefore);
	TestTrue(TEXT("Falloff-Schaden plausibel: HP >= Health - Damage"),
		Worm->Health >= HealthBefore - Knockback.Damage);

	// 2. Knockback-Impuls: Wurm von Explosionszentrum weg.
	// ApplyKnockbackExplosion setzt Velocity direkt (deterministisch, auch headless);
	// LaunchCharacter allein waere hier no-op (Pending-Launch wird erst im Movement-Tick konsumiert).
	const FVector LaunchVelocity = Worm->GetVelocity();
	TestTrue(TEXT("Launch-Impuls radial (X-Komponente > 0)"), LaunchVelocity.X > 0.0f);
	TestTrue(TEXT("Launch-Impuls mit Aufwaerts-Anteil (Z-Komponente > 0)"), LaunchVelocity.Z > 0.0f);

	// 3. bIsKnockedBack = true gesetzt
	TestTrue(TEXT("bIsKnockedBack nach Explosion true"), Worm->bIsKnockedBack);

	// 4. IsSimulationSettled: false waehrend Knockback-Flug
	// BlueprintNativeEvent-Interface: Execute_IsSimulationSettled(const UWormSimulationBlocker&) statt direktem IsSimulationSettled
	TestFalse(TEXT("IsSimulationSettled false waehrend Knockback"),
		Worm->Execute_IsSimulationSettled(Worm));

	// 5. Registry-Builder "KnockbackAndDamage" baut gueltigen Payload
	UWormPayloadRegistry* Registry = NewObject<UWormPayloadRegistry>(GetTransientPackage());
	Registry->Initialize();
	FInstancedStruct BuiltPayload;
	TestTrue(TEXT("Registry baut KnockbackAndDamage-Payload"),
		Registry->BuildPayload(TEXT("KnockbackAndDamage"), BuiltPayload));
	const FWormKnockbackPayload* BuiltKnockback = BuiltPayload.GetPtr<FWormKnockbackPayload>();
	TestNotNull(TEXT("KnockbackAndDamage-Payload typkorrekt"), BuiltKnockback);
	if (BuiltKnockback)
	{
		TestTrue(TEXT("KnockbackAndDamage: Damage > 0"), BuiltKnockback->Damage > 0.0f);
		TestTrue(TEXT("KnockbackAndDamage: KnockbackForce > 0"), BuiltKnockback->KnockbackForce > 0.0f);
	}

	Worm->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING