#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormIslandGenerator.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormProjectileBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "EngineUtils.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormGameplayMoveRotateFireAndCraterTest,
	"Worms.Gameplay.MoveRotateFireAndCrater",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormGameplayMoveRotateFireAndCraterTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormVoxelWorld* VoxelWorld = TestWorld->SpawnActor<AWormVoxelWorld>();
	if (!TestTrue(TEXT("AWormVoxelWorld gespawnt"), VoxelWorld != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	const WormsIsland::FWormIslandParams Params;
	VoxelWorld->InitializeWorld([](const FIntVector&, UWormVoxelChunkComponent&) {});
	const float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(0.0f, 0.0f, Params);
	const float SafeZ = SurfaceZ + 96.0f + 50.0f;

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>(FVector(0.0f, 0.0f, SafeZ), FRotator::ZeroRotator);
	if (!TestTrue(TEXT("AWormCharacter gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	Worm->SetTurnInputEnabled(true, true);
	UCharacterMovementComponent* MoveComp = Worm->GetCharacterMovement();
	MoveComp->SetMovementMode(MOVE_Walking);

	// 1. Move + Look
	const FVector StartLoc = Worm->GetActorLocation();
	const float StartYaw = Worm->GetActorRotation().Yaw;
	Worm->HandleMove(FInputActionValue(FVector2D(0.0f, 1.0f)));
	const FVector PendingInput = Worm->ConsumeMovementInputVector();
	TestTrue(TEXT("Move-Input aktiv"), PendingInput.X > 0.5f);
	Worm->SetActorLocation(StartLoc + PendingInput * (MoveComp->MaxWalkSpeed * 0.5f));
	TestTrue(TEXT("Displacement > 50 cm"), FVector::Dist2D(StartLoc, Worm->GetActorLocation()) > 50.0f);

	Worm->HandleLook(FInputActionValue(FVector2D(15.0f, 5.0f)));
	TestTrue(TEXT("Yaw > 10 Grad"), FMath::Abs(FRotator::NormalizeAxis(Worm->GetActorRotation().Yaw - StartYaw)) > 10.0f);

	// 2. Fire -> AWormProjectileBase spawns (even without explicit DefaultWeaponClass)
	Worm->ChargeFireStarted();
	Worm->ChargeFireCompleted();

	AWormProjectileBase* SpawnedProj = nullptr;
	for (TActorIterator<AWormProjectileBase> It(TestWorld); It; ++It)
	{
		SpawnedProj = *It;
		break;
	}
	TestNotNull(TEXT("AWormProjectileBase nach LMB gespawnt"), SpawnedProj);

	// 3. Detonate -> ApplySphericalCrater runs without error & destroys projectile
	if (SpawnedProj)
	{
		SpawnedProj->Detonate(FVector(0.0f, 0.0f, SurfaceZ));
		TestTrue(TEXT("Projektil nach Detonation zerstoert"), !IsValid(SpawnedProj));
	}

	// Warten bis async Chunk-Rebuilds fertig sind, bevor TestWorld zerstoert wird
	for (int32 Wait = 0; Wait < 100 && !VoxelWorld->IsSimulationSettled(); ++Wait)
	{
		FPlatformProcess::Sleep(0.01f);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
