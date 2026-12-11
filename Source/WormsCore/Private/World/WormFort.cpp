#include "World/WormFort.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Movement/WormCharacter.h"
#include "Engine/World.h"

AWormFort::AWormFort()
{
	PrimaryActorTick.bCanEverTick = true;

	// FortMesh (Root).
	FortMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FortMesh"));
	SetRootComponent(FortMesh);

	// TriggerSphere (Debug-Visualisierung, Kollisionslos).
	TriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerSphere"));
	TriggerSphere->SetupAttachment(FortMesh);
	TriggerSphere->SetSphereRadius(TriggerRadius);
	TriggerSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TriggerSphere->SetHiddenInGame(true);
}

void AWormFort::BeginPlay()
{
	Super::BeginPlay();

	SpawnBossWorm();
	SpawnDefenses();
}

void AWormFort::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Wind-Tick (für Ballistik-Simulation).
	WindTickAccumulator += DeltaSeconds;
}

bool AWormFort::IsPlayerSquadInTriggerRange() const
{
	// Hole World & GameMode.
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// Hole aktiven Spieler-Pawn (falls vorhanden).
	if (APawn* PlayerPawn = World->GetFirstPlayerController()->GetPawn())
	{
		const float Distance = FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation());
		return Distance <= TriggerRadius;
	}

	return false;
}

void AWormFort::CaptureFort()
{
	bIsCaptured = true;

	UE_LOG(LogTemp, Log, TEXT("AWormFort: '%s' erobert (Fraktion %d)"), *FortName, static_cast<int32>(Faction));
}

void AWormFort::SpawnBossWorm()
{
	// Spawn Boss-Wurm über Fort-Location.
	FVector SpawnLocation = GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	BossWorm = GetWorld()->SpawnActor<AWormCharacter>(SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	if (BossWorm)
	{
		BossWorm->SetActorScale3D(FVector(1.5f, 1.5f, 1.5f)); // Größerer Boss.
		UE_LOG(LogTemp, Log, TEXT("AWormFort: Boss-Wurm gespawned für '%s'"), *FortName);
	}
}

void AWormFort::SpawnDefenses()
{
	// TODO P4.2b: Geschütztürme, Minenfelder spawnen.
	UE_LOG(LogTemp, Log, TEXT("AWormFort: Verteidigungsanlagen gespawned für '%s'"), *FortName);
}