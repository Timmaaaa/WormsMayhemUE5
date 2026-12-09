#include "World/WormDestructibleProp.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Movement/WormCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DrawDebugHelpers.h"

AWormDestructibleProp::AWormDestructibleProp()
{
	PrimaryActorTick.bCanEverTick = true;

	PropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PropMesh"));
	RootComponent = PropMesh;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetupAttachment(RootComponent);
	CollisionSphere->SetSphereRadius(40.0f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->OnComponentHit.AddDynamic(this, &AWormDestructibleProp::HandleCollision);

	ProximityBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ProximityBox"));
	ProximityBox->SetupAttachment(RootComponent);
	ProximityBox->SetBoxExtent(FVector(150.0f, 150.0f, 150.0f));
	ProximityBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ProximityBox->SetCollisionResponseToAllChannels(ECR_Overlap);
	ProximityBox->OnComponentBeginOverlap.AddDynamic(this, &AWormDestructibleProp::HandleProximityBeginOverlap);

	ExplosionFX = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExplosionFX"));
	ExplosionFX->SetupAttachment(RootComponent);
	ExplosionFX->SetVisibility(false);
}

void AWormDestructibleProp::PostInitializeComponents()
{
	Super::PostInitializeComponents();
}

void AWormDestructibleProp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bExploding && !bExploded)
	{
		ExplosionTimer += DeltaTime;
		if (ExplosionTimer >= ExplosionDelay)
		{
			Explode();
		}
	}
}

bool AWormDestructibleProp::IsSimulationSettled_Implementation() const
{
	return !bExploding && !bExploded;
}

void AWormDestructibleProp::TriggerExplosion()
{
	if (bExploding || bExploded)
	{
		return;
	}

	bExploding = true;
	ExplosionTimer = 0.0f;

	UE_LOG(LogTemp, Log, TEXT("WormDestructibleProp: Explosion triggered (delay %.2fs)"), ExplosionDelay);
}

void AWormDestructibleProp::ApplyPropDamage(float Damage, AActor* DamageCauser)
{
	if (bExploded)
	{
		return;
	}

	Health -= Damage;
	if (Health <= 0.0f)
	{
		TriggerExplosion();
	}
}

void AWormDestructibleProp::Explode()
{
	if (bExploded)
	{
		return;
	}

	bExploded = true;

	UE_LOG(LogTemp, Log, TEXT("WormDestructibleProp: Exploding at %s"), *GetActorLocation().ToString());

	// Explosion-FX abspielen.
	if (ExplosionFX)
	{
		ExplosionFX->SetVisibility(true);
		ExplosionFX->ActivateSystem();
	}

	// Schaden + Kettenreaktion an Umgebung.
	ApplyExplosionToSurroundings();

	// Delegate feuern.
	OnPropDestroyed.Broadcast(this);

	// Prop nach kurzer Delay zerstoeren.
	SetLifeSpan(2.0f);
}

void AWormDestructibleProp::ApplyExplosionToSurroundings()
{
	// Finde alle Würmer im Radius.
	TArray<AActor*> FoundActors;
	UKismetSystemLibrary::SphereOverlapActors(this, GetActorLocation(), ExplosionRadius,
		{}, AWormCharacter::StaticClass(), {}, FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (AWormCharacter* Worm = Cast<AWormCharacter>(Actor))
		{
			const float Distance = FVector::Dist(Worm->GetActorLocation(), GetActorLocation());
			const float DamageFalloff = FMath::Max(0.0f, 1.0f - (Distance / ExplosionRadius));
			const float FinalDamage = ExplosionDamage * DamageFalloff;

			Worm->ApplyDamage(FinalDamage, this);
			UE_LOG(LogTemp, Log, TEXT("WormDestructibleProp: Damage %f to %s"), FinalDamage, *Worm->GetName());
		}
	}

	// Finde alle anderen Props im Radius (Kettenreaktion).
	TArray<AActor*> FoundProps;
	UKismetSystemLibrary::SphereOverlapActors(this, GetActorLocation(), ExplosionRadius,
		{}, AWormDestructibleProp::StaticClass(), {}, FoundProps);

	for (AActor* Actor : FoundProps)
	{
		if (AWormDestructibleProp* Prop = Cast<AWormDestructibleProp>(Actor); Prop != this)
		{
			Prop->ApplyPropDamage(ExplosionDamage * 0.5f, this);
		}
	}
}

void AWormDestructibleProp::HandleCollision(UPrimitiveComponent* Comp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector OtherBodyIndex, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		// Bei Kontakt mit Wurm: Schaden zufuegen.
		if (AWormCharacter* Worm = Cast<AWormCharacter>(OtherActor))
		{
			TriggerExplosion();
		}
	}
}

void AWormDestructibleProp::HandleProximityBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Nur fuer ProximityMine relevant.
	if (PropType == EPropType::ProximityMine)
	{
		if (AWormCharacter* Worm = Cast<AWormCharacter>(OtherActor))
		{
			UE_LOG(LogTemp, Log, TEXT("WormDestructibleProp: Mine triggered by %s"), *Worm->GetName());
			TriggerExplosion();
		}
	}
}