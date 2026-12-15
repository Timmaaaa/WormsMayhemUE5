#include "Weapons/WormBallisticsComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

UWormBallisticsComponent::UWormBallisticsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	TrajectoryPreviewComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("TrajectoryPreview"));
	TrajectoryPreviewComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TrajectoryPreviewComponent->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		TrajectoryPreviewComponent->SetStaticMesh(SphereMesh.Object);
	}
}

void UWormBallisticsComponent::Launch(const FVector& InitialVelocity)
{
	// Owner ist typischerweise das Projektil (AActor an der Mündung), kein APawn:
	// Startposition muss vom Owner-Actor kommen, sonst bleibt CurrentPosition auf
	// (0,0,0) und die gesamte Flugbahn wird vom Weltursprung aus getrace't
	// (Krater landeten unter der Insel).
	if (const AActor* Owner = GetOwner())
	{
		CurrentPosition = Owner->GetActorLocation();
	}

	// P5.3: 2D-Plane-Lock nur im 2D-Modus.
	CurrentVelocity = InitialVelocity;
	if (bLockTo2DPlane)
	{
		CurrentVelocity.Y = 0.0f;
	}
	bInFlight = true;
}

void UWormBallisticsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInFlight)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Identische Parameter wie PredictTrajectory: gleiche Substeps, Gravitation und Wind.
	const FVector Gravity = World->GetGravityZ() * GravityScale * FVector::UpVector;

	// P5.3: 2D-Plane-Lock nur im 2D-Modus.
	FVector LocalWind = WindVelocity;
	if (bLockTo2DPlane)
	{
		CurrentVelocity.Y = 0.0f;
		LocalWind.Y = 0.0f;
	}

	float RemainingTime = DeltaTime;
	while (RemainingTime > 0.0f && bInFlight)
	{
		const float StepTime = FMath::Min(RemainingTime, SubstepDeltaTime);
		PerformSubstep(StepTime, Gravity, LocalWind);
		RemainingTime -= StepTime;
	}
}

void UWormBallisticsComponent::PredictTrajectory(const FVector& StartPosition, const FVector& InitialVelocity,
	TArray<FWormTrajectoryPoint>& OutPoints, float MaxTime, float PointSpacing) const
{
	OutPoints.Reset();
	// World-Kontext: Owner-Welt oder expliziter Ueberschreiber (Headless-Tests ohne Owner).
	UWorld* World = PredictWorldOverride.IsValid() ? PredictWorldOverride.Get() : GetWorld();
	if (!World || MaxTime <= 0.0f)
	{
		return;
	}

	// Identische Physik wie TickComponent/PerformSubstep: gleiche 1/120s-Substeps,
	// gleiche Gravitation (GravityScale) und gleicher Wind-Term (Wind * WindInfluenceScale).
	const FVector Gravity = World->GetGravityZ() * GravityScale * FVector::UpVector;

	// P5.3: 2D-Plane-Lock nur im 2D-Modus.
	FVector Position = StartPosition;
	FVector Velocity = InitialVelocity;
	FVector LocalWind = WindVelocity;
	if (bLockTo2DPlane)
	{
		Velocity.Y = 0.0f;
		LocalWind.Y = 0.0f;
	}

	float Elapsed = 0.0f;
	float TimeSinceSample = 0.0f;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());
	if (ShooterPawn.IsValid())
	{
		QueryParams.AddIgnoredActor(ShooterPawn.Get());
	}

	while (Elapsed < MaxTime)
	{
		// Exakt wie PerformSubstep: Acceleration = Gravity + (Wind * WindInfluenceScale)
		const FVector Acceleration = Gravity + (LocalWind * WindInfluenceScale);
		Velocity += Acceleration * SubstepDeltaTime;
		const FVector NewPosition = Position + Velocity * SubstepDeltaTime;
		Elapsed += SubstepDeltaTime;
		TimeSinceSample += SubstepDeltaTime;

		FHitResult Hit;
		const bool bBlockingHit = World->LineTraceSingleByChannel(
			Hit, Position, NewPosition, ECC_Visibility, QueryParams);

		if (TimeSinceSample >= PointSpacing || bBlockingHit)
		{
			FWormTrajectoryPoint Point;
			if (bBlockingHit)
			{
				Point.Location = Hit.ImpactPoint;
				Point.bHit = true;
			}
			else
			{
				Point.Location = NewPosition;
			}
			Point.Velocity = Velocity;
			Point.Time = Elapsed;
			OutPoints.Add(Point);
			TimeSinceSample = 0.0f;
		}

		if (bBlockingHit)
		{
			break;
		}

		Position = NewPosition;
	}
}

void UWormBallisticsComponent::PerformSubstep(float StepTime, const FVector& Gravity, const FVector& Wind)
{
	const FVector Acceleration = Gravity + (Wind * WindInfluenceScale);

	CurrentVelocity += Acceleration * StepTime;
	const FVector NewPosition = CurrentPosition + CurrentVelocity * StepTime;

	FCollisionQueryParams QueryParams;
	// Ignore the owner (the projectile itself) so it doesn't collide with its own mesh.
	QueryParams.AddIgnoredActor(GetOwner());
	// Ignore the shooter so the projectile doesn't instantly detonate against the worm's capsule.
	if (ShooterPawn.IsValid())
	{
		QueryParams.AddIgnoredActor(ShooterPawn.Get());
	}

	FHitResult Hit;
	bool bBlockingHit = GetWorld()->LineTraceSingleByChannel(
		Hit, CurrentPosition, NewPosition, ECC_Visibility, QueryParams);

	if (bBlockingHit)
	{
		HandleHit(Hit);
		return;
	}

	CurrentPosition = NewPosition;
	// Sichtbares Projektil (oder Pawn-Owner) auf der Simulationsbahn halten.
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorLocation(CurrentPosition, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void UWormBallisticsComponent::HandleHit(const FHitResult& Hit)
{
	bInFlight = false;
	CurrentPosition = Hit.ImpactPoint;
	OnProjectileHit.Broadcast(Hit.ImpactPoint, Hit.GetActor());
}

void UWormBallisticsComponent::ShowTrajectory(const TArray<FWormTrajectoryPoint>& Points)
{
	if (!TrajectoryPreviewComponent || !TrajectoryPreviewComponent->GetStaticMesh())
	{
		return;
	}

	TrajectoryPreviewComponent->ClearInstances();

	for (const FWormTrajectoryPoint& Point : Points)
	{
		const FTransform InstanceTransform(FRotator::ZeroRotator, Point.Location, FVector(0.3f, 0.3f, 0.3f));
		TrajectoryPreviewComponent->AddInstance(InstanceTransform);
	}

	TrajectoryPreviewComponent->SetVisibility(true, true);
}

void UWormBallisticsComponent::HideTrajectory()
{
	if (TrajectoryPreviewComponent)
	{
		TrajectoryPreviewComponent->ClearInstances();
		TrajectoryPreviewComponent->SetVisibility(false, true);
	}
}