#include "World/WormCratePickup.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/PlayerController.h"

AWormCratePickup::AWormCratePickup()
{
	PrimaryActorTick.bCanEverTick = true;

	CrateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrateMesh"));
	SetRootComponent(CrateMesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		CrateMesh->SetStaticMesh(CubeMesh.Object);
		CrateMesh->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.5f));
	}

	ParachuteMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ParachuteMesh"));
	ParachuteMesh->SetupAttachment(RootComponent);
	ParachuteMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 100.0f));
	ParachuteMesh->SetRelativeScale3D(FVector(1.5f, 1.5f, 0.3f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		ParachuteMesh->SetStaticMesh(SphereMesh.Object);
	}

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->SetupAttachment(RootComponent);
	CollisionSphere->SetSphereRadius(60.0f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);

	bIsFalling = true;
}

void AWormCratePickup::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (CollisionSphere)
	{
		CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AWormCratePickup::HandleCollision);
	}

	InitialSpawnZ = GetActorLocation().Z;
	bIsFalling = true;
	SetFalling(true);
}

void AWormCratePickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsFalling && !bIsCollecting)
	{
		FVector NewLocation = GetActorLocation();
		NewLocation.Z -= FallSpeed * DeltaTime;
		SetActorLocation(NewLocation);

		// Ground contact (approximate Z < 100)
		if (NewLocation.Z < 100.0f)
		{
			SetActorLocation(FVector(NewLocation.X, NewLocation.Y, 100.0f));
			SetFalling(false);
			bIsFalling = false;
		}
	}
}

bool AWormCratePickup::IsSimulationSettled_Implementation() const
{
	return !bIsFalling;
}

void AWormCratePickup::Collect(AWormCharacter* Collector)
{
	if (!Collector || bIsCollecting)
	{
		return;
	}

	bIsCollecting = true;

	if (RewardWeapon)
	{
		// Random weapon assignment (Placeholder: just grant weapon DA reference)
		UE_LOG(LogTemp, Log, TEXT("WormCratePickup: Granting weapon reward"));
	}
	else if (RewardHealth > 0.0f)
	{
		Collector->Heal(RewardHealth);
		UE_LOG(LogTemp, Log, TEXT("WormCratePickup: Healing %f HP"), RewardHealth);
	}

	DestroyCrate();
}

void AWormCratePickup::DestroyCrate()
{
	SetLifeSpan(0.5f);
}

void AWormCratePickup::HandleCollision(UPrimitiveComponent* Comp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AWormCharacter* Worm = Cast<AWormCharacter>(OtherActor);
	if (Worm && !bIsCollecting)
	{
		Collect(Worm);
	}
}