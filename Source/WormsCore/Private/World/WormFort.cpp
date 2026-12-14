#include "World/WormFort.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Movement/WormCharacter.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Progression/WormProgressionSubsystem.h"
#include "Engine/GameInstance.h"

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
	if (bIsCaptured)
	{
		return;
	}

	bIsCaptured = true;

	// XP & Währung vergeben.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWormProgressionSubsystem* Progression = GI->GetSubsystem<UWormProgressionSubsystem>())
		{
			Progression->AddXP(CaptureXPReward);
			Progression->AddCurrency(CaptureCurrencyReward);

			// P4.2d: World-State — Fort als erobert markieren (Schnellreise, Boss-Blueprints, Gebiete).
			Progression->MarkFortCaptured(FortName, Faction);

			UE_LOG(LogTemp, Log, TEXT("AWormFort: Belohnung vergeben — %d XP, %d Währung"), CaptureXPReward, CaptureCurrencyReward);
		}
	}

	// P4.2d: Flaggen-Visual aktualisieren (Spieler-Farbe).
	UpdateFlagVisual();

	UE_LOG(LogTemp, Log, TEXT("AWormFort: '%s' erobert (Fraktion %d)"), *FortName, static_cast<int32>(Faction));
}

void AWormFort::UpdateFlagVisual()
{
	// Placeholder: In einer echten Implementierung würde hier die Flagge visuell aktualisiert.
	// Für jetzt: nur Log (Material-Parameter-Änderung folgt mit Flaggen-Mesh-Asset).
	UE_LOG(LogTemp, Log, TEXT("AWormFort: Flagge '%s' aktualisiert (erobert)"), *FortName);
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
		BossWorm->MaxHealth = 200.0f; // Boss hat mehr HP.
		BossWorm->Health = 200.0f; // Boss startet voll.
		UE_LOG(LogTemp, Log, TEXT("AWormFort: Boss-Wurm gespawned für '%s'"), *FortName);
	}
}

void AWormFort::SpawnDefenses()
{
	// Spawn 2 Geschütztürme (PointLights als einfache Visualisierung).
	FActorSpawnParameters LightParams;
	LightParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < 2; ++i)
	{
		FVector LightOffset(200.0f * (i == 0 ? 1 : -1), 0.0f, 150.0f);
		FVector LightLocation = GetActorLocation() + LightOffset;

		AActor* LightActor = GetWorld()->SpawnActor<AActor>(LightLocation, FRotator::ZeroRotator, LightParams);
		if (LightActor)
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(LightActor);
			Light->SetIntensity(5000.0f);
			Light->SetLightColor(FLinearColor(1.0f, 0.2f, 0.2f)); // Rote Warnlights.
			Light->RegisterComponent();
			Light->AttachToComponent(LightActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("AWormFort: Verteidigungsanlagen gespawned für '%s'"), *FortName);
}