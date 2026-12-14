#if !UE_BUILD_SHIPPING

#include "Misc/AutomationTest.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormBallisticsReplication, "Worms.P5.1A.BallisticsReplication", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormBallisticsReplication::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world created"), TestWorld))
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("TestProjectile");
	AWormProjectileBase* TestProjectile = TestWorld->SpawnActor<AWormProjectileBase>(AWormProjectileBase::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!TestNotNull(TEXT("Test projectile spawned"), TestProjectile))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	UWormBallisticsComponent* BallisticsComp = TestProjectile->FindComponentByClass<UWormBallisticsComponent>();
	TestNotNull(TEXT("Ballistics component exists"), BallisticsComp);

	// Verify replicated properties are initialized to zero.
	TestEqual(TEXT("ReplicatedLaunchVelocity initialized"), TestProjectile->GetReplicatedLaunchVelocity(), FVector::ZeroVector);
	TestEqual(TEXT("ReplicatedLaunchPosition initialized"), TestProjectile->GetReplicatedLaunchPosition(), FVector::ZeroVector);
	TestEqual(TEXT("ReplicatedWindVelocity initialized"), TestProjectile->GetReplicatedWindVelocity(), FVector::ZeroVector);
	TestEqual(TEXT("ReplicatedPayloadCount initialized"), TestProjectile->GetReplicatedPayloadCount(), 0);

	// Test SyncLaunchStateToClients (server pushes launch state)
	const FVector TestVelocity(500.0f, 100.0f, 200.0f);
	const FVector TestPosition(100.0f, 200.0f, 300.0f);
	const FVector TestWind(50.0f, -25.0f, 0.0f);

	TestProjectile->SyncLaunchStateForTest(TestVelocity, TestPosition, TestWind);

	TestEqual(TEXT("Launch velocity synced"), TestProjectile->GetReplicatedLaunchVelocity(), TestVelocity);
	TestEqual(TEXT("Launch position synced"), TestProjectile->GetReplicatedLaunchPosition(), TestPosition);
	TestEqual(TEXT("Wind velocity synced"), TestProjectile->GetReplicatedWindVelocity(), TestWind);
	TestEqual(TEXT("Payload count synced (no payloads)"), TestProjectile->GetReplicatedPayloadCount(), 0);

	// Test with wind velocity set via ballistics component
	BallisticsComp->SetWind(TestWind, 1.0f);
	TestProjectile->SyncLaunchStateForTest(TestVelocity, TestPosition, BallisticsComp->GetWindVelocity());
	TestEqual(TEXT("Wind velocity from ballistics synced"), TestProjectile->GetReplicatedWindVelocity(), TestWind);

	// Cleanup
	TestProjectile->Destroy();
	TestWorld->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING