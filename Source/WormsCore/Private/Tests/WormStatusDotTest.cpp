#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormPayloadRegistry.h"
#include "GameplayTagContainer.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormStatusDoTTest,
	"Worms.Weapons.Payloads.StatusDoT",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormStatusDoTTest::RunTest(const FString& Parameters)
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

	const FVector ImpactPoint(0.0f, 0.0f, 0.0f);
	const FGameplayTag PoisonTag = FGameplayTag::RequestGameplayTag(TEXT("Worms.Status.Poison"));

	// 1. Status-Payload anwenden (direkt)
	FWormStatusPayload Status;
	Status.StatusTag = PoisonTag;
	Status.Duration = 3.0f;
	Status.TickDamage = 10.0f;
	Status.Radius = 300.0f;

	Worm->SetActorLocation(FVector(100.0f, 0.0f, 0.0f));
	// Instigator = Wurm: liefert World-Kontext fuer TActorIterator (Headless-Test hat kein Projectile)
	Status.Execute(ImpactPoint, Worm);

	// 2. Status auf Wurm gespeichert -> ProcessStatusEffects wendet DoT an
	const float HealthBefore = Worm->Health;
	Worm->ProcessStatusEffects();
	TestTrue(TEXT("DoT-Schaden bei ProcessStatusEffects: HP gesunken"), Worm->Health < HealthBefore);
	TestTrue(TEXT("DoT-Schaden = TickDamage (10)"), FMath::IsNearlyEqual(HealthBefore - Worm->Health, 10.0f));

	// 3. Dauer sinkt um 1.0 pro TurnEnd-Tick; nach Ablauf (3 Ticks) kein Schaden mehr
	Worm->ProcessStatusEffects();
	Worm->ProcessStatusEffects();
	const float HealthAfterExpiry = Worm->Health;
	Worm->ProcessStatusEffects(); // Duration jetzt 0 -> entfernt, kein Schaden
	TestTrue(TEXT("Nach Ablauf: kein weiterer DoT-Schaden"), FMath::IsNearlyEqual(Worm->Health, HealthAfterExpiry));

	// 3b. Kein Restrunden-Signal nach Ablauf (Restdauer <= 0)
	TestTrue(TEXT("Status abgelaufen: Restdauer <= 0 oder kein aktiver Status"),
		!Worm->HasActiveStatus(PoisonTag) || Worm->GetStatusRemainingDuration(PoisonTag) <= 0.0f);

	// 4. Registry-Builder "StatusDoT" baut gueltigen Payload mit Poison-Tag
	UWormPayloadRegistry* Registry = NewObject<UWormPayloadRegistry>(GetTransientPackage());
	Registry->Initialize();
	FInstancedStruct BuiltPayload;
	TestTrue(TEXT("Registry baut StatusDoT-Payload"), Registry->BuildPayload(TEXT("StatusDoT"), BuiltPayload));
	const FWormStatusPayload* BuiltStatus = BuiltPayload.GetPtr<FWormStatusPayload>();
	TestNotNull(TEXT("StatusDoT-Payload typkorrekt"), BuiltStatus);
	if (BuiltStatus)
	{
		TestTrue(TEXT("StatusDoT: StatusTag = Poison"), BuiltStatus->StatusTag == PoisonTag);
		TestTrue(TEXT("StatusDoT: TickDamage > 0"), BuiltStatus->TickDamage > 0.0f);
		TestTrue(TEXT("StatusDoT: Duration > 0"), BuiltStatus->Duration > 0.0f);
	}

	// 5. Payload-Execute-Pfad: Wurm ausserhalb Radius wird nicht betroffen
	AWormCharacter* FarWorm = TestWorld->SpawnActor<AWormCharacter>();
	FarWorm->SetActorLocation(FVector(2000.0f, 0.0f, 0.0f));
	const float FarHealthBefore = FarWorm->Health;
	Status.Execute(ImpactPoint, FarWorm);
	FarWorm->ProcessStatusEffects();
	TestTrue(TEXT("Wuermer ausserhalb Radius: kein DoT-Schaden"), FMath::IsNearlyEqual(FarWorm->Health, FarHealthBefore));

	Worm->Destroy();
	FarWorm->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING