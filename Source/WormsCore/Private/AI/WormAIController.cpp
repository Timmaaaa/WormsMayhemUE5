#include "AI/WormAIController.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormBallisticsComponent.h"
#include "GameMode/WormGameMode.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"

AWormAIController::AWormAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Nur waehrend AI-Zug aktiv.
}

void AWormAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ControlledWorm = Cast<AWormCharacter>(InPawn);
	if (ControlledWorm.IsValid())
	{
		CachedBallistics = ControlledWorm->GetBallisticsComponent();
		UE_LOG(LogTemp, Log, TEXT("AIController: Possessed worm %s"), *ControlledWorm->GetName());
	}
}

void AWormAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// AI-Tick nur aktiv waehrend ExecuteAITurn() (kein permanentes Polling).
}

AWormCharacter* AWormAIController::SelectBestTarget()
{
	if (!ControlledWorm.IsValid())
	{
		return nullptr;
	}

	AWormGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWormGameMode>() : nullptr;
	if (!GameMode)
	{
		return nullptr;
	}

	// Finde alle feindlichen Würmer (anderes Team).
	const int32 MyTeam = ControlledWorm->TeamIndex;
	TArray<AWormCharacter*> EnemyWorms;

	for (const TObjectPtr<AWormCharacter>& Worm : GameMode->GetTeamQueue(0))
	{
		if (Worm && Worm != ControlledWorm.Get() && Worm->TeamIndex != MyTeam)
		{
			EnemyWorms.Add(Worm.Get());
		}
	}
	for (const TObjectPtr<AWormCharacter>& Worm : GameMode->GetTeamQueue(1))
	{
		if (Worm && Worm != ControlledWorm.Get() && Worm->TeamIndex != MyTeam)
		{
			EnemyWorms.Add(Worm.Get());
		}
	}

	if (EnemyWorms.Num() == 0)
	{
		return nullptr;
	}

	// Waehle Wurm mit hoechstem Score.
	AWormCharacter* BestTarget = nullptr;
	float BestScore = TNumericLimits<float>::Lowest();

	for (AWormCharacter* Enemy : EnemyWorms)
	{
		const float Score = EvaluateTargetScore(Enemy);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestTarget = Enemy;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("AIController: Selected target %s (score %.2f)"),
		BestTarget ? *BestTarget->GetName() : TEXT("None"), BestScore);

	return BestTarget;
}

float AWormAIController::EvaluateTargetScore(const AWormCharacter* EnemyWorm) const
{
	if (!EnemyWorm)
	{
		return 0.0f;
	}

	const float HealthScore = ScoreHealth(EnemyWorm);
	const float ElevationScore = ScoreElevation(EnemyWorm);
	const float HazardScore = ScoreHazardProximity(EnemyWorm);
	const float ClusteringScore = ScoreClustering(EnemyWorm);

	// Gewichtete Summe (HP niedrig = hoeherer Score).
	return HealthScore * 0.4f + ElevationScore * 0.2f + HazardScore * 0.3f + ClusteringScore * 0.1f;
}

float AWormAIController::ScoreHealth(const AWormCharacter* Worm) const
{
	if (!Worm)
	{
		return 0.0f;
	}

	// Niedrige HP = besser (invertiert: 1.0 = fast tot, 0.0 = voll).
	return 1.0f - (Worm->Health / Worm->MaxHealth);
}

float AWormAIController::ScoreElevation(const AWormCharacter* Worm) const
{
	if (!Worm)
	{
		return 0.0f;
	}

	// Hoehe = schwerer zu treffen, aber auch besserer Score (taktische Herausforderung).
	// Normalisiert: 0.0 = tiefliegend, 1.0 = hoch oben.
	const float Z = Worm->GetActorLocation().Z;
	return FMath::Clamp((Z + 500.0f) / 2000.0f, 0.0f, 1.0f);
}

float AWormAIController::ScoreHazardProximity(const AWormCharacter* Worm) const
{
	if (!Worm || !GetWorld())
	{
		return 0.0f;
	}

	// Pruefe ob Wurm nahe an Abgrund/Wasser (KillZ oder CurrentWaterZ).
	AWormGameMode* GameMode = GetWorld()->GetAuthGameMode<AWormGameMode>();
	if (!GameMode)
	{
		return 0.0f;
	}

	const float WormZ = Worm->GetActorLocation().Z;
	const float KillZ = -500.0f;
	const float WaterZ = GameMode->GetCurrentWaterZ();

	// Distance to hazard (kleiner = besser).
	const float DistToKillZ = FMath::Abs(WormZ - KillZ);
	const float DistToWater = FMath::Abs(WormZ - WaterZ);
	const float MinDist = FMath::Min(DistToKillZ, DistToWater);

	// Normalisiert: 1.0 = sehr nah (< 200 units), 0.0 = weit weg (> 1000 units).
	return FMath::GetMappedRangeValueClamped(FVector2D(200.0f, 1000.0f), FVector2D(1.0f, 0.0f), MinDist);
}

float AWormAIController::ScoreClustering(const AWormCharacter* Worm) const
{
	if (!Worm || !GetWorld())
	{
		return 0.0f;
	}

	// Zaehle gegnerische Wuermer in der Naehe (klumpig = schlechter).
	AWormGameMode* GameMode = GetWorld()->GetAuthGameMode<AWormGameMode>();
	if (!GameMode)
	{
		return 0.0f;
	}

	int32 NearbyEnemies = 0;
	const FVector MyLocation = Worm->GetActorLocation();
	const float ClusteringRadius = 500.0f;

	// Pruefe beide Teams (feindliche Wuermer koennten in beiden Queues sein).
	for (int32 TeamIdx = 0; TeamIdx < 2; ++TeamIdx)
	{
		for (const TObjectPtr<AWormCharacter>& Other : GameMode->GetTeamQueue(TeamIdx))
		{
			if (Other && Other != Worm && Other->TeamIndex != Worm->TeamIndex)
			{
				const float Dist = FVector::Dist(MyLocation, Other->GetActorLocation());
				if (Dist <= ClusteringRadius)
				{
					++NearbyEnemies;
				}
			}
		}
	}

	// Wenige Nachbarn = isoliert = besserer Score.
	return FMath::GetMappedRangeValueClamped(FVector2D(0.0f, 5.0f), FVector2D(1.0f, 0.0f), static_cast<float>(NearbyEnemies));
}

bool AWormAIController::CalculateBallistics(const FVector& TargetLocation, FVector& OutInitialVelocity, float& OutChargePower)
{
	if (!CachedBallistics.IsValid() || !ControlledWorm.IsValid())
	{
		return false;
	}

	const FVector StartLocation = ControlledWorm->GetActorLocation();
	const FVector Direction = (TargetLocation - StartLocation).GetSafeNormal();

	// Basis-Schusskraft (von Waffe).
	const float BaseForce = 3000.0f;

	// Iterativer Solver: teste verschiedene Winkel (45 Grad = optimal ueber flache Distanz).
	FVector BestVelocity = FVector::ZeroVector;
	float BestError = TNumericLimits<float>::Max();

	for (float Angle = 30.0f; Angle <= 60.0f; Angle += 5.0f)
	{
		const float AngleRad = FMath::DegreesToRadians(Angle);
		const FVector TestDirection = FVector(Direction.X, Direction.Y, FMath::Tan(AngleRad)).GetSafeNormal();
		const FVector TestVelocity = TestDirection * BaseForce;

		// PredictTrajectory: simuliere Flug bis Einschlag.
		TArray<FWormTrajectoryPoint> TrajectoryPoints;
		CachedBallistics->PredictTrajectory(StartLocation, TestVelocity, TrajectoryPoints, 5.0f, 0.05f);

		// Finde Punkt am naeher an TargetLocation.
		for (const FWormTrajectoryPoint& Point : TrajectoryPoints)
		{
			const float Dist = FVector::Dist(Point.Location, TargetLocation);
			if (Dist < BestError)
			{
				BestError = Dist;
				BestVelocity = TestVelocity;
			}
		}
	}

	if (!BestVelocity.IsNearlyZero())
	{
		OutInitialVelocity = BestVelocity;
		OutChargePower = 1.0f; // Full charge fuer AI (einfach).

		// Skill-basierter Schussfehler (Rookie = grosser Fehler).
		const FVector NoisyVelocity = ApplySkillBasedError(OutInitialVelocity);
		OutInitialVelocity = NoisyVelocity;

		UE_LOG(LogTemp, Log, TEXT("AIController: Calculated ballistics — error %.2f, velocity %s"),
			BestError, *OutInitialVelocity.ToString());

		return true;
	}

	return false;
}

FVector AWormAIController::ApplySkillBasedError(const FVector& Direction) const
{
	float ErrorMultiplier = 0.0f;

	switch (SkillLevel)
	{
	case EAISkillLevel::Rookie:
		ErrorMultiplier = 0.3f; // +-30% Schussfehler.
		break;
	case EAISkillLevel::Veteran:
		ErrorMultiplier = 0.15f; // +-15%.
		break;
	case EAISkillLevel::MayhemMaster:
		ErrorMultiplier = 0.05f; // +-5%.
		break;
	}

	// Fuege zufaelligen Fehler hinzu (Random-Direction-Offset).
	const FVector RandomOffset = FMath::VRand() * ErrorMultiplier * Direction.Size();
	return Direction + RandomOffset;
}

void AWormAIController::ExecuteAITurn()
{
	if (!ControlledWorm.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: ExecuteAITurn — no controlled worm"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("AIController: Executing AI turn"));

	// 1. Ziel waehlen.
	AWormCharacter* Target = SelectBestTarget();
	if (!Target)
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: No valid target found, skipping turn"));
		return;
	}

	// 2. Ballistik berechnen.
	FVector InitialVelocity;
	float ChargePower;
	if (!CalculateBallistics(Target->GetActorLocation(), InitialVelocity, ChargePower))
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: Ballistics calculation failed"));
		return;
	}

	// 3. Schiessen (Placeholder: direkt Projectile spawnen; echte Waffe via AWormWeaponToolBase).
	UE_LOG(LogTemp, Log, TEXT("AIController: Firing at %s with velocity %s"),
		*Target->GetName(), *InitialVelocity.ToString());

	// TODO: Integration mit AWormWeaponToolBase (Waffe ausstatten + Fire-Routine aufrufen).
	// Fuer jetzt: Log-only, Turn-End wird vom GameMode getriggert.
}

FVector AWormAIController::FindSafePosition() const
{
	if (!ControlledWorm.IsValid() || !GetWorld())
	{
		return FVector::ZeroVector;
	}

	const FVector CurrentLocation = ControlledWorm->GetActorLocation();

	// Pruefe umliegende Positionen auf Gefahren (Minen, Wasser, Abgrund).
	// Placeholder: einfache Heuristik — move away from water/kill Z.
	AWormGameMode* GameMode = GetWorld()->GetAuthGameMode<AWormGameMode>();
	if (!GameMode)
	{
		return CurrentLocation;
	}

	const float WaterZ = GameMode->GetCurrentWaterZ();
	const float KillZ = -500.0f;

	// Wenn Wurm nahe an Wasser/KillZ: move up + horizontal away.
	if (CurrentLocation.Z < WaterZ + 200.0f || CurrentLocation.Z < KillZ + 300.0f)
	{
		// Simple offset: move 300 units up + random horizontal.
		const FVector SafeOffset = FVector(FMath::FRandRange(-300.0f, 300.0f), FMath::FRandRange(-300.0f, 300.0f), 300.0f);
		const FVector NewLocation = CurrentLocation + SafeOffset;

		UE_LOG(LogTemp, Log, TEXT("AIController: Safe position found at %s (was in danger)"), *NewLocation.ToString());
		return NewLocation;
	}

	// Default: stay in place.
	return CurrentLocation;
}

bool AWormAIController::ShouldUseJetpack() const
{
	if (!ControlledWorm.IsValid())
	{
		return false;
	}

	// Jetpack nur bei hoeheren Skill-Leveln (Veteran+).
	if (SkillLevel == EAISkillLevel::Rookie)
	{
		return false;
	}

	// Nutze Jetpack wenn Wurm in Gefahr (nah an Wasser/KillZ).
	const FVector Location = ControlledWorm->GetActorLocation();
	AWormGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWormGameMode>() : nullptr;
	if (!GameMode)
	{
		return false;
	}

	const float WaterZ = GameMode->GetCurrentWaterZ();
	const float KillZ = -500.0f;

	return Location.Z < WaterZ + 400.0f || Location.Z < KillZ + 500.0f;
}

bool AWormAIController::ShouldUseRope() const
{
	// Ninja-Seil nur bei Mayhem-Master (hoechster Skill).
	return SkillLevel == EAISkillLevel::MayhemMaster;
}

void AWormAIController::ExecuteSafeMovement()
{
	if (!ControlledWorm.IsValid())
	{
		return;
	}

	// Finde sichere Position.
	const FVector SafeLocation = FindSafePosition();

	// Teleport-Placeholder (echte Bewegung via Input-Actions in BP).
	ControlledWorm->SetActorLocation(SafeLocation);

	UE_LOG(LogTemp, Log, TEXT("AIController: Executed safe movement to %s"), *SafeLocation.ToString());
}

void AWormAIController::PerformAITurn()
{
	if (!ControlledWorm.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: PerformAITurn — no controlled worm"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("AIController: Starting AI turn"));

	// 1. Sichere Position finden (falls in Gefahr).
	if (ShouldUseJetpack() || ShouldUseRope())
	{
		ExecuteSafeMovement();
	}

	// 2. Ziel wählen.
	AWormCharacter* Target = SelectBestTarget();
	if (!Target)
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: No valid target found, skipping turn"));
		return;
	}

	// 3. Ballistik berechnen.
	FVector InitialVelocity;
	float ChargePower;
	if (!CalculateBallistics(Target->GetActorLocation(), InitialVelocity, ChargePower))
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: Ballistics calculation failed"));
		return;
	}

	// 4. Schuss ausführen (Waffe equipped + Fire-Routine).
	if (AWormWeaponToolBase* Weapon = ControlledWorm->GetSelectedWeapon())
	{
		const FVector FireDirection = InitialVelocity.GetSafeNormal();
		Weapon->Fire(ControlledWorm->GetActorLocation(), FireDirection, InitialVelocity.Size());

		UE_LOG(LogTemp, Log, TEXT("AIController: Fired weapon at %s"), *Target->GetName());
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("AIController: No weapon equipped"));
	}

	// 5. Turn beenden (GameMode triggert Phase-Übergang).
	if (AWormGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AWormGameMode>() : nullptr)
	{
		GameMode->NotifyShotFired();
	}
}