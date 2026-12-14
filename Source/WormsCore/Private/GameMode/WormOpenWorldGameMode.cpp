#include "GameMode/WormOpenWorldGameMode.h"
#include "Movement/WormCharacter.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormIslandGenerator.h"
#include "Progression/WormProgressionSubsystem.h"
#include "World/WormFort.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMeshActor.h"

AWormOpenWorldGameMode::AWormOpenWorldGameMode()
{
	// AWormCharacter als Default-Pawn, um TNotNull-Crash zu vermeiden.
	DefaultPawnClass = AWormCharacter::StaticClass();
}

void AWormOpenWorldGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// Progression-Subsystem holen (GameInstance-Subsystem).
	if (UGameInstance* GI = GetGameInstance())
	{
		ProgressionSubsystem = GI->GetSubsystem<UWormProgressionSubsystem>();
	}

	// Overworld-Voxel-Welt spawnen und generieren.
	SpawnVoxelWorld();
	GenerateOpenWorld();

	// Squad-Würmer spawnen.
	SpawnSquadWorms();

	// Lighting-Fallbacks.
	SpawnLightingFallback();

	// Gegnerische Forts spawnen (P4.2b).
	SpawnForts();

	// P4.2d: Prüfe ob alle Forts bereits erobert wurden (Load aus SaveGame).
	CheckWorldState();
}

void AWormOpenWorldGameMode::StartPlay()
{
	Super::StartPlay();

	// Aktiven Wurm possessen.
	PossessActiveWorm();

	UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: StartPlay — %d Squad-Würmer, Seed=%d, Islands=%d"),
		SquadWorms.Num(), WorldSeed, IslandCount);
}

void AWormOpenWorldGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Wind-Velocity (für Ballistik) — einfach deterministisch aus Seed.
	const FRandomStream Stream(WorldSeed);
	const float WindRad = Stream.FRandRange(0.0f, 2.0f * PI);
	const float WindStrength = Stream.FRandRange(50.0f, 200.0f);
	WindVelocity = FVector(FMath::Cos(WindRad), FMath::Sin(WindRad), 0.0f) * WindStrength;
}

void AWormOpenWorldGameMode::CycleToNextWorm()
{
	if (SquadWorms.IsEmpty())
	{
		return;
	}

	ActiveWormIndex = (ActiveWormIndex + 1) % SquadWorms.Num();
	PossessActiveWorm();

	UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Squad-Wechsel zu Wurm %d/%d"),
		ActiveWormIndex + 1, SquadWorms.Num());
}

void AWormOpenWorldGameMode::PossessActiveWorm()
{
	if (!SquadWorms.IsValidIndex(ActiveWormIndex))
	{
		return;
	}

	AWormCharacter* ActiveWorm = SquadWorms[ActiveWormIndex].Get();
	if (!ActiveWorm)
	{
		return;
	}

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->Possess(ActiveWorm);
		PC->SetViewTargetWithBlend(ActiveWorm, 0.25f, EViewTargetBlendFunction::VTBlend_Cubic);
		UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Wurm %d possessiert"), ActiveWormIndex);
	}
}

void AWormOpenWorldGameMode::SpawnSquadWorms()
{
	// 3 Würmer als Squad-Default.
	const int32 SquadSize = 3;

	for (int32 i = 0; i < SquadSize; ++i)
	{
		FVector SpawnLocation(500.0f * i, 0.0f, 800.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AWormCharacter* Worm = GetWorld()->SpawnActor<AWormCharacter>(
			FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

		if (Worm)
		{
			Worm->SetActorLocation(SpawnLocation);
			SquadWorms.Add(Worm);
			UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Squad-Wurm %d gespawned bei (%.0f, %.0f, %.0f)"),
				i + 1, SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z);
		}
	}
}

void AWormOpenWorldGameMode::GenerateOpenWorld()
{
	if (!OpenWorldVoxelWorld)
	{
		UE_LOG(LogTemp, Error, TEXT("OpenWorldGameMode: OpenWorld-Voxel-Welt nicht initialisiert"));
		return;
	}

	OpenWorldVoxelWorld->ChunkGridDimensions = ChunkGridDimensions;

	// Archipel-Parameter: mehrere Inseln verteilt.
	WormsIsland::FWormIslandParams IslandParams;
	IslandParams.IslandRadius = IslandRadius;
	IslandParams.IslandCount = IslandCount;
	IslandParams.IslandSpacing = IslandRadius * 2.5f;
	IslandParams.Seed = WorldSeed;
	IslandParams.PeakHeight = 400.0f;
	IslandParams.NoiseAmplitude = 120.0f;
	IslandParams.PalmDensity = 0.2f;
	IslandParams.CavernDensity = 0.1f;

	OpenWorldVoxelWorld->InitializeWorld([&IslandParams](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& Chunk)
	{
		const TFunctionRef<int32(const FVector&)> MaterialFunc =
			[&IslandParams](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandMaterialId(WorldPos, IslandParams);
			};

		Chunk.InitializeFromDensityFunction(
			[&IslandParams](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandDensity(WorldPos, IslandParams);
			},
			&MaterialFunc);
	});

	UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Overworld generiert — %d Chunks, %d Inseln"),
		OpenWorldVoxelWorld->GetChunkSpatialHash().Num(), IslandCount);
}

void AWormOpenWorldGameMode::SpawnVoxelWorld()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Name = MakeUniqueObjectName(GetWorld(), AWormVoxelWorld::StaticClass(), TEXT("OpenWorldVoxelWorld"));

	OpenWorldVoxelWorld = GetWorld()->SpawnActor<AWormVoxelWorld>(
		AWormVoxelWorld::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

	if (!OpenWorldVoxelWorld)
	{
		UE_LOG(LogTemp, Error, TEXT("OpenWorldGameMode: OpenWorld-Voxel-Welt konnte nicht gespawnt werden"));
	}
}

void AWormOpenWorldGameMode::SpawnLightingFallback()
{
	// DirectionalLight.
	FActorSpawnParameters LightParams;
	LightParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ADirectionalLight* DirectionalLight = GetWorld()->SpawnActor<ADirectionalLight>(
		FVector(0.0f, 0.0f, 1000.0f), FRotator(-45.0f, -45.0f, 0.0f), LightParams);

	if (DirectionalLight)
	{
		DirectionalLight->GetLightComponent()->SetIntensity(10.0f);
	}

	// SkyLight.
	ASkyLight* SkyLight = GetWorld()->SpawnActor<ASkyLight>(
		FVector(0.0f, 0.0f, 500.0f), FRotator::ZeroRotator, LightParams);

	// SkyAtmosphere.
	AActor* AtmosphereActor = GetWorld()->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, LightParams);
	if (AtmosphereActor)
	{
		USkyAtmosphereComponent* Atmosphere = NewObject<USkyAtmosphereComponent>(AtmosphereActor);
		Atmosphere->RegisterComponent();
		Atmosphere->AttachToComponent(AtmosphereActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	}

	UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Lighting-Fallbacks gespawned"));
}

void AWormOpenWorldGameMode::SpawnForts()
{
	// 3 Forts spawnen (Rost-Brigade, Tiefsee-Korsaren, Obsidian-Garde).
	const int32 NumForts = 3;

	for (int32 i = 0; i < NumForts; ++i)
	{
		FVector SpawnLocation(1000.0f * i, 2000.0f, 500.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AWormFort* Fort = GetWorld()->SpawnActor<AWormFort>(
			FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

		if (Fort)
		{
			Fort->SetActorLocation(SpawnLocation);

			// Weise Fraktion zu.
			switch (i)
			{
			case 0: Fort->Faction = EWormFortFaction::RostBrigade; Fort->FortName = TEXT("Rost-Brigade Festung"); break;
			case 1: Fort->Faction = EWormFortFaction::TiefseeKorsaren; Fort->FortName = TEXT("Tiefsee-Korsaren Basis"); break;
			case 2: Fort->Faction = EWormFortFaction::ObsidianGarde; Fort->FortName = TEXT("Obsidian-Garde Zitadelle"); break;
			}

			SpawnedForts.Add(Fort);
			UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Fort '%s' gespawned bei (%.0f, %.0f, %.0f)"),
				*Fort->FortName, SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: %d Forts gespawned"), SpawnedForts.Num());
}

void AWormOpenWorldGameMode::CheckWorldState()
{
	if (!ProgressionSubsystem)
	{
		return;
	}

	// Prüfe ob alle Forts erobert wurden.
	if (ProgressionSubsystem->AreAllFortsCaptured())
	{
		bAreasUnlocked = true;
		SpawnUnlockableBridges();
		UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Alle Forts erobert — Gebiete & Brücken freigeschaltet"));
	}

	// Initialisiere Schnellreise-Punkte.
	for (AWormFort* Fort : SpawnedForts)
	{
		if (Fort && ProgressionSubsystem->IsFortCaptured(Fort->FortName))
		{
			Fort->bIsCaptured = true;
			Fort->bIsFastTravelPoint = true;
			Fort->FastTravelPoint = Fort->GetActorLocation() + FVector(0.0f, 0.0f, 150.0f);
			UnlockedFastTravelPoints.Add(Fort);
			Fort->UpdateFlagVisual();
			UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Fort '%s' bereits erobert — Schnellreise-Punkt aktiviert"), *Fort->FortName);
		}
	}
}

bool AWormOpenWorldGameMode::FastTravelToFort(AWormFort* TargetFort)
{
	if (!TargetFort || !TargetFort->bIsFastTravelPoint)
	{
		UE_LOG(LogTemp, Warning, TEXT("OpenWorldGameMode: Fast-Travel zu '%s' nicht verfügbar"), TargetFort ? *TargetFort->FortName : TEXT("null"));
		return false;
	}

	// Teleportiere aktiven Wurm zum Schnellreise-Punkt.
	if (SquadWorms.IsValidIndex(ActiveWormIndex))
	{
		AWormCharacter* ActiveWorm = SquadWorms[ActiveWormIndex].Get();
		if (ActiveWorm)
		{
			ActiveWorm->SetActorLocation(TargetFort->FastTravelPoint);
			if (UCharacterMovementComponent* MoveComp = ActiveWorm->GetCharacterMovement())
			{
				MoveComp->Velocity = FVector::ZeroVector;
			}
			UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Fast-Travel zu '%s' abgeschlossen"), *TargetFort->FortName);
			return true;
		}
	}

	return false;
}

bool AWormOpenWorldGameMode::IsFortFastTravelPoint(AWormFort* Fort) const
{
	return Fort && Fort->bIsFastTravelPoint;
}

void AWormOpenWorldGameMode::SpawnUnlockableBridges()
{
	// Spawned Brücken zwischen Inseln wenn alle Forts erobert.
	// Placeholder: 2 Brücken (Nord-Süd, Ost-West).
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Brücke 1: Nord-Süd.
	FVector Bridge1Location(0.0f, 2000.0f, 400.0f);
	AActor* Bridge1 = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(), Bridge1Location, FRotator::ZeroRotator, SpawnParams);
	if (Bridge1)
	{
		Bridge1->SetActorScale3D(FVector(20.0f, 2.0f, 0.5f));
		UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Brücke 1 (Nord-Süd) gespawned"));
	}

	// Brücke 2: Ost-West.
	FVector Bridge2Location(2000.0f, 0.0f, 400.0f);
	AActor* Bridge2 = GetWorld()->SpawnActor<AStaticMeshActor>(
		AStaticMeshActor::StaticClass(), Bridge2Location, FRotator(0.0f, 90.0f, 0.0f), SpawnParams);
	if (Bridge2)
	{
		Bridge2->SetActorScale3D(FVector(20.0f, 2.0f, 0.5f));
		UE_LOG(LogTemp, Log, TEXT("OpenWorldGameMode: Brücke 2 (Ost-West) gespawned"));
	}
}