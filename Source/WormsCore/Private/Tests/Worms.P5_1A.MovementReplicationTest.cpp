#if !UE_BUILD_SHIPPING

#include "Misc/AutomationTest.h"
#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormMovementReplication, "Worms.P5.1A.MovementReplication", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormMovementReplication::RunTest(const FString& Parameters)
{
	// Create test world
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Test world created"), TestWorld))
	{
		return false;
	}

	// Spawn a WormCharacter
	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("TestWorm");
	AWormCharacter* TestWorm = TestWorld->SpawnActor<AWormCharacter>(AWormCharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!TestNotNull(TEXT("Test worm spawned"), TestWorm))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Verify replicated properties exist and are initialized
	TestEqual(TEXT("ReplicatedAimPitch initialized"), TestWorm->GetReplicatedAimPitch(), 0.0f);
	TestEqual(TEXT("ReplicatedJetpackActive initialized"), TestWorm->GetReplicatedJetpackActive(), false);
	TestEqual(TEXT("ReplicatedParachuteActive initialized"), TestWorm->GetReplicatedParachuteActive(), false);
	TestEqual(TEXT("ReplicatedRopeAnchor initialized"), TestWorm->GetReplicatedRopeAnchor(), FVector::ZeroVector);
	TestEqual(TEXT("ReplicatedRopeLength initialized"), TestWorm->GetReplicatedRopeLength(), 0.0f);
	TestEqual(TEXT("ReplicatedMoveInputX initialized"), TestWorm->GetReplicatedMoveInputX(), 0.0f);
	TestEqual(TEXT("ReplicatedMoveInputY initialized"), TestWorm->GetReplicatedMoveInputY(), 0.0f);

	// Test SyncMovementStateToClients
	TestWorm->SyncMovementStateForTest();
	
	// Verify jetpack state syncs
	UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(TestWorm->GetCharacterMovement());
	TestNotNull(TEXT("Movement component exists"), MoveComp);
	
	if (MoveComp)
	{
		MoveComp->ActivateJetpack();
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Jetpack state synced"), TestWorm->GetReplicatedJetpackActive(), true);
		
		MoveComp->DeactivateJetpack();
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Jetpack deactivate synced"), TestWorm->GetReplicatedJetpackActive(), false);
		
		MoveComp->ActivateParachute();
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Parachute state synced"), TestWorm->GetReplicatedParachuteActive(), true);
		
		MoveComp->DeactivateParachute();
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Parachute deactivate synced"), TestWorm->GetReplicatedParachuteActive(), false);
	}

	// Test rope state sync
	UWormRopeComponent* RopeComp = TestWorm->FindComponentByClass<UWormRopeComponent>();
	TestNotNull(TEXT("Rope component exists"), RopeComp);
	
	if (RopeComp)
	{
		RopeComp->AdjustLength(500.0f);
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Rope length synced"), TestWorm->GetReplicatedRopeLength(), 500.0f);
		
		RopeComp->DetachRope();
		TestWorm->SyncMovementStateForTest();
		TestEqual(TEXT("Rope anchor reset on detach"), TestWorm->GetReplicatedRopeAnchor(), FVector::ZeroVector);
		TestEqual(TEXT("Rope length reset on detach"), TestWorm->GetReplicatedRopeLength(), 0.0f);
	}

	// Test aim pitch sync
	TestWorm->SetReplicatedAimPitchForTest(45.0f);
	TestEqual(TEXT("Aim pitch can be set"), TestWorm->GetReplicatedAimPitch(), 45.0f);

	// Test move input sync
	TestWorm->SetReplicatedMoveInputXForTest(1.0f);
	TestWorm->SetReplicatedMoveInputYForTest(-0.5f);
	TestEqual(TEXT("Move input X set"), TestWorm->GetReplicatedMoveInputX(), 1.0f);
	TestEqual(TEXT("Move input Y set"), TestWorm->GetReplicatedMoveInputY(), -0.5f);

	// Cleanup
	TestWorm->Destroy();
	TestWorld->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING