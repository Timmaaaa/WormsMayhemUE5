#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormPayloadEffect.h"
#include "Weapons/WormWeaponDefinition.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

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

	// P5.1A: Server syncs initial state to clients.
	if (GetLocalRole() == ROLE_Authority && BallisticsComponent)
	{
		SyncLaunchStateToClients(BallisticsComponent->GetCurrentVelocity(), GetActorLocation(), BallisticsComponent->GetWindVelocity());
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

		// P5.1A: Server syncs launch state to clients after launch.
		if (GetLocalRole() == ROLE_Authority)
		{
			SyncLaunchStateToClients(InitialVelocity, GetActorLocation(), BallisticsComponent->GetWindVelocity());
		}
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

	UE_LOG(LogTemp, Warning, TEXT("[EXPLOSION] Detonate @ %s — WeaponPayloads=%d ExtraPayloads=%d"),
		*ImpactPoint.ToCompactString(),
		bHasWeaponPayloads ? WeaponDefinition->OnDetonatePayloads.Num() : 0,
		ExtraPayloads.Num());

	if (!bHasWeaponPayloads && ExtraPayloads.IsEmpty())
	{
		// Default: Voll-Explosion am Einschlag. FWormCraterPayload traegt jetzt
		// Krater + Flächenschaden + Knockback in einem Payload (Siehe Execute()).
		FWormCraterPayload DefaultCrater;
		DefaultCrater.CraterRadius = 250.0f;
		DefaultCrater.Execute(ImpactPoint, this);

		UE_LOG(LogTemp, Warning, TEXT("[EXPLOSION] Default-Voll-Explosion ausgefuehrt (Krater 250 + Schaden 30 / Radius 450)"));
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

void AWormProjectileBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWormProjectileBase, ReplicatedLaunchVelocity);
	DOREPLIFETIME(AWormProjectileBase, ReplicatedLaunchPosition);
	DOREPLIFETIME(AWormProjectileBase, ReplicatedWindVelocity);
	DOREPLIFETIME(AWormProjectileBase, ReplicatedPayloadCount);
}

void AWormProjectileBase::SyncLaunchStateToClients(const FVector& LaunchVelocity, const FVector& LaunchPosition, const FVector& WindVelocity)
{
	ReplicatedLaunchVelocity = LaunchVelocity;
	ReplicatedLaunchPosition = LaunchPosition;
	ReplicatedWindVelocity = WindVelocity;

	const int32 PayloadCount = (WeaponDefinition && !WeaponDefinition->OnDetonatePayloads.IsEmpty())
		? WeaponDefinition->OnDetonatePayloads.Num() : ExtraPayloads.Num();
	ReplicatedPayloadCount = PayloadCount;
}

void AWormProjectileBase::OnRep_LaunchVelocity()
{
	// Clients: launch velocity synced (for client-side prediction/debug).
}

void AWormProjectileBase::OnRep_LaunchPosition()
{
	// Clients: launch position synced.
}

void AWormProjectileBase::OnRep_WindVelocity()
{
	// Clients: wind velocity synced (for deterministic trajectory prediction).
}

void AWormProjectileBase::OnRep_PayloadCount()
{
	// Clients: payload count synced (indicates which weapon/payload type).
}