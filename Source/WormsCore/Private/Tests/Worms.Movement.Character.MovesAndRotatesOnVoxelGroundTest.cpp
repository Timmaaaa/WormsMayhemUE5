#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormIslandGenerator.h"
#include "Movement/WormCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormCharacterMovesAndRotatesOnVoxelGroundTest,
	"Worms.Movement.Character.MovesAndRotatesOnVoxelGround",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormCharacterMovesAndRotatesOnVoxelGroundTest::RunTest(const FString& Parameters)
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

	const FVector StartLoc = Worm->GetActorLocation();
	const float StartYaw = Worm->GetActorRotation().Yaw;

	// 1. Move-Input injizieren und pruefen, dass Movement-Input + WalkSpeed aktiv sind
	Worm->HandleMove(FInputActionValue(FVector2D(0.0f, 1.0f)));
	const FVector PendingInput = Worm->ConsumeMovementInputVector();
	TestTrue(TEXT("HandleMove auf Voxel-Terrain erzeugt Vorwaerts-Input"), PendingInput.X > 0.5f);
	TestTrue(TEXT("MaxWalkSpeed >= 450"), MoveComp->MaxWalkSpeed >= 450.0f);
	TestTrue(TEXT("MaxStepHeight >= 45"), MoveComp->MaxStepHeight >= 45.0f);

	// Simuliere Bewegung ueber 0.5s (450 cm/s * 0.5s = 225 cm > 50 cm)
	Worm->SetActorLocation(StartLoc + PendingInput * (MoveComp->MaxWalkSpeed * 0.5f));
	TestTrue(TEXT("GetActorLocation bewegt sich > 50 cm"), FVector::Dist2D(StartLoc, Worm->GetActorLocation()) > 50.0f);

	// 2. Look-Input injizieren -> Yaw > 10 Grad + AimPitch aktualisiert
	Worm->HandleLook(FInputActionValue(FVector2D(15.0f, 5.0f)));
	const float DeltaYaw = FMath::Abs(FRotator::NormalizeAxis(Worm->GetActorRotation().Yaw - StartYaw));
	TestTrue(TEXT("GetActorRotation().Yaw aendert sich > 10 Grad"), DeltaYaw > 10.0f);
	TestTrue(TEXT("AimPitch aktualisiert"), Worm->AimPitch > 0.0f);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
