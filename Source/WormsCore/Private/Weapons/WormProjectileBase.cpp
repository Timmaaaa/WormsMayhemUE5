#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormWeaponDefinition.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AWormProjectileBase::AWormProjectileBase()
{
	PrimaryActorTick.bCanEverTick = true;
	BallisticsComponent = CreateDefaultSubobject<UWormBallisticsComponent>(TEXT("BallisticsComponent"));

	// P5.1: Greybox-Kugel (sichtbares Projektil, skaliert ~0.25).
	GreyboxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxMesh"));
	SetRootComponent(GreyboxMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		GreyboxMesh->SetStaticMesh(SphereMesh.Object);
		GreyboxMesh->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
	}
}

void AWormProjectileBase::BeginPlay()
{
	Super::BeginPlay();

	if (BallisticsComponent)
	{
		BallisticsComponent->OnProjectileHit.AddDynamic(this, &AWormProjectileBase::HandleHit);

		// Paket C: identische Wind-/Gravitationsparameter wie die Ballistik-Vorschau.
		// WindInfluence kommt aus der Waffendefinition (Fallback 1.0), falls gesetzt.
		const float WindInfluenceValue = (WeaponDefinition && WeaponDefinition->WindInfluence != 0.0f)
			? WeaponDefinition->WindInfluence : 1.0f;
		if (AWormGameMode* GameMode = GetWorld() ? Cast<AWormGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
		{
			BallisticsComponent->SetWind(GameMode->WindVelocity, WindInfluenceValue);
			if (GameMode->ActiveScheme)
			{
				BallisticsComponent->SetGravityScale(GameMode->ActiveScheme->GravityScale);
			}
		}
	}
}

void AWormProjectileBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (GetActorLocation().Z < -500.0f)
	{
		Destroy();
	}
}

void AWormProjectileBase::LaunchProjectile(const FVector& InitialVelocity)
{
	if (BallisticsComponent)
	{
		BallisticsComponent->Launch(InitialVelocity);
	}
}

bool AWormProjectileBase::IsSimulationSettled_Implementation() const
{
	if (BallisticsComponent)
	{
		return !BallisticsComponent->IsInFlight();
	}
	return true;
}

void AWormProjectileBase::HandleHit(const FVector& HitLocation, AActor* /*HitActor*/)
{
	Detonate(HitLocation);
}

void AWormProjectileBase::Detonate(const FVector& ImpactPoint)
{
	auto ExecutePayloads = [this, ImpactPoint](const TArray<FInstancedStruct>& Payloads)
	{
		for (const FInstancedStruct& Payload : Payloads)
		{
			if (const FWormPayloadEffect* Effect = Payload.GetPtr<FWormPayloadEffect>())
			{
				Effect->Execute(ImpactPoint, this);
			}
		}
	};

	const bool bHasWeaponPayloads = WeaponDefinition && !WeaponDefinition->OnDetonatePayloads.IsEmpty();
	if (bHasWeaponPayloads)
	{
		ExecutePayloads(WeaponDefinition->OnDetonatePayloads);
	}
	ExecutePayloads(ExtraPayloads);

	if (!bHasWeaponPayloads && ExtraPayloads.IsEmpty())
	{
		FWormCraterPayload DefaultCrater;
		DefaultCrater.CraterRadius = 250.0f;
		DefaultCrater.Execute(ImpactPoint, this);
	}

	OnProjectileLanded.Broadcast(ImpactPoint);
	OnProjectileDetonated(ImpactPoint);
	Destroy();
}

void AWormProjectileBase::SetShooterForTrajectory(APawn* InShooter)
{
	if (BallisticsComponent)
	{
		BallisticsComponent->SetShooterPawn(InShooter);
	}
}

void AWormProjectileBase::OnProjectileDetonated_Implementation(const FVector& ImpactPoint)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}