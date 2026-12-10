#include "Movement/WormRopeComponent.h"
#include "Movement/WormMovementComponent.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

UWormRopeComponent::UWormRopeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// P5.1: Greybox-Visualisierung der aktiven Seil-Segmente (Cylinder-Instanzen).
	RopeSegmentInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("RopeSegments"));
	RopeSegmentInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RopeSegmentInstances->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		RopeSegmentInstances->SetStaticMesh(CylinderMesh.Object);
	}
}

void UWormRopeComponent::FireRope(const FVector& TargetLocation)
{
	WrapPoints.Reset();
	CurrentRopeLength = 0.0f;
	bIsRopeAttached = false;

	TraceAndWrapRope(TargetLocation);

	if (WrapPoints.Num() > 0)
	{
		bIsRopeAttached = true;
		AnchorPoint = WrapPoints.Last();
		PrimaryComponentTick.bCanEverTick = true;
		UpdateRopeVisuals();

		if (ACharacter* CharOwner = Cast<ACharacter>(GetOwner()))
		{
			if (UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(CharOwner->GetCharacterMovement()))
			{
				MoveComp->SetMovementMode(MOVE_Custom, 100);
			}
		}
	}
}

void UWormRopeComponent::DetachRope()
{
	bIsRopeAttached = false;
	WrapPoints.Reset();
	CurrentRopeLength = 0.0f;
	PrimaryComponentTick.bCanEverTick = false;
	UpdateRopeVisuals();

	if (ACharacter* CharOwner = Cast<ACharacter>(GetOwner()))
	{
		if (UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(CharOwner->GetCharacterMovement()))
		{
			MoveComp->SetMovementMode(MOVE_Falling);
		}
	}
}

void UWormRopeComponent::AdjustLength(float NewLength)
{
	CurrentRopeLength = FMath::Max(0.0f, NewLength);
	UpdateRopeVisuals();
}

void UWormRopeComponent::UpdateRopeVisuals()
{
	if (!RopeSegmentInstances || !RopeSegmentInstances->GetStaticMesh())
	{
		return;
	}

	RopeSegmentInstances->ClearInstances();

	if (!bIsRopeAttached || WrapPoints.Num() == 0)
	{
		RopeSegmentInstances->SetVisibility(false, true);
		return;
	}

	// Segmente: Wurm -> WrapPoints[0] -> ... -> AnchorPoint.
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor)
	{
		return;
	}

	const FVector Start = OwnerActor->GetActorLocation();
	FVector Prev = Start;
	for (const FVector& Point : WrapPoints)
	{
		const FVector Dir = Point - Prev;
		const float SegLen = Dir.Size();
		if (SegLen > KINDA_SMALL_NUMBER)
		{
			const FVector Mid = Prev + Dir * 0.5f;
			const FRotator SegRot = Dir.Rotation();
			// Zylinder-Default: Laenge entlang Z. Skalierung: X/Y-Dicke, Z=SegLaenge (Base-Cylinder Laenge 100).
			const FTransform WorldT(SegRot, Mid, FVector(0.05f, 0.05f, SegLen / 100.0f));
			RopeSegmentInstances->AddInstance(WorldT);
		}
		Prev = Point;
	}

	RopeSegmentInstances->SetVisibility(true, true);
}

void UWormRopeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsRopeAttached && WrapPoints.Num() > 0)
	{
		SolvePendulumConstraint(DeltaTime);
	}
}

void UWormRopeComponent::TraceAndWrapRope(const FVector& TargetLocation)
{
	const AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !GetWorld())
	{
		return;
	}

	FVector TraceStart = OwnerActor->GetActorLocation();
	FVector TraceDir = (TargetLocation - TraceStart).GetSafeNormal();
	if (TraceDir.IsNearlyZero())
	{
		return;
	}

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());

	// Multi-bounce trace to find wrap points
	FVector CurrentStart = TraceStart;
	const FVector MaxReach = TraceDir * 5000.0f;
	float RemainingDist = (MaxReach - TraceStart).Size();

	for (int32 Bounce = 0; Bounce < 8; ++Bounce)
	{
		FHitResult Hit;
		bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, CurrentStart, CurrentStart + TraceDir * RemainingDist, ECC_Visibility, QueryParams);
		if (!bHit)
		{
			break;
		}

		// Paket D: bAllowRopeAttach am Trefferpunkt prüfen.
		AWormVoxelWorld* VoxelWorld = nullptr;
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			if (AWormVoxelWorld* VW = Cast<AWormVoxelWorld>(*It))
			{
				VoxelWorld = VW;
				break;
			}
		}

		if (VoxelWorld)
		{
			if (UWormVoxelChunkComponent* Chunk = VoxelWorld->GetChunkAtWorldPos(Hit.ImpactPoint))
			{
				int32 LocalX, LocalY, LocalZ;
				if (Chunk->WorldToLocalVoxel(Hit.ImpactPoint, LocalX, LocalY, LocalZ))
				{
					float Density;
					int32 MaterialId;
					if (Chunk->GetVoxelDensity(LocalX, LocalY, LocalZ, Density, MaterialId))
					{
						if (!VoxelWorld->GetMaterialRopeAttach(MaterialId))
						{
							// Material erlaubt kein Seil-Haken (z.B. Steel/Obsidian): abprallen lassen.
							break;
						}
					}
				}
			}
		}

		WrapPoints.Add(Hit.ImpactPoint);
		RemainingDist -= FVector::Dist(CurrentStart, Hit.ImpactPoint);

		// Reflect direction off surface normal for wrap tracing
		const FVector Normal = Hit.ImpactNormal;
		TraceDir = (TraceDir - (2.0f * FVector::DotProduct(TraceDir, Normal) * Normal)).GetSafeNormal();
		CurrentStart = Hit.ImpactPoint + TraceDir * KINDA_SMALL_NUMBER;

		if (RemainingDist <= 0.0f)
		{
			break;
		}
	}

	if (WrapPoints.Num() > 0)
	{
		// Total rope length = sum of all segments
		float TotalLength = FVector::Dist(TraceStart, WrapPoints[0]);
		for (int32 i = 1; i < WrapPoints.Num(); ++i)
		{
			TotalLength += FVector::Dist(WrapPoints[i - 1], WrapPoints[i]);
		}
		CurrentRopeLength = TotalLength;
		AnchorPoint = WrapPoints.Last();
	}
}

void UWormRopeComponent::SolvePendulumConstraint(float DeltaTime)
{
	if (DeltaTime <= 0.0f || !GetOwner())
	{
		return;
	}

	const FVector CurrentPos = GetOwner()->GetActorLocation();
	const FVector ToAnchor = AnchorPoint - CurrentPos;
	const float DistToAnchor = ToAnchor.Size();

	if (DistToAnchor <= CurrentRopeLength)
	{
		return;
	}

	// Pendulum constraint: project velocity onto sphere surface, keep radial component inward
	const FVector RopeDir = ToAnchor / DistToAnchor;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ACharacter* CharOwner = Cast<ACharacter>(GetOwner());
	if (!CharOwner)
	{
		return;
	}

	UCharacterMovementComponent* MoveComp = CharOwner->GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	FVector Vel = MoveComp->Velocity;

	// Decompose velocity into radial and tangential components
	const float RadialSpeed = FVector::DotProduct(Vel, RopeDir);
	const FVector TangentialVel = Vel - (RopeDir * RadialSpeed);

	// If moving outward, cancel radial component (with damping)
	if (RadialSpeed > 0.0f)
	{
		Vel = TangentialVel + (RopeDir * RadialSpeed * (1.0f - RopeStiffness));
	}
	else
	{
		Vel = TangentialVel;
	}

	// Apply damping
	Vel *= (1.0f - RopeDamping * DeltaTime);

	MoveComp->Velocity = Vel;

	// Clamp position to rope sphere
	const FVector ConstrainedPos = AnchorPoint - (RopeDir * CurrentRopeLength);
	CharOwner->SetActorLocation(ConstrainedPos, false, nullptr, ETeleportType::TeleportPhysics);
}