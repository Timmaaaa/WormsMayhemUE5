#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "WormBallisticsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnProjectileHit, const FVector&, HitLocation, AActor*, HitActor);

/** Ein Punkt der vorhergesagten Flugbahn (Paket C: Aim-Mode-Parabel-Vorschau). */
USTRUCT(BlueprintType)
struct FWormTrajectoryPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Time = 0.0f;

	/** True, wenn die Simulation an dieser Stelle gegen Geometrie trifft. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHit = false;
};

UCLASS(ClassGroup=(Worms), meta=(BlueprintSpawnableComponent))
class WORMSCORE_API UWormBallisticsComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UWormBallisticsComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void Launch(const FVector& InitialVelocity);

	/** Setzt den World-Kontext explizit (Headless-Tests: Component ohne Owner). */
	void SetPredictWorld(UWorld* InWorld) { PredictWorldOverride = InWorld; }

	/** Setzt die Windparameter; Flight und PredictTrajectory nutzen identische Werte. */
	void SetWind(const FVector& InWindVelocity, float InWindInfluence)
	{
		WindVelocity = InWindVelocity;
		WindInfluenceScale = InWindInfluence;
	}

	/** Setzt den Gravitationsskalierungsfaktor (Scheme GravityScale); 1.0 = Projekt-Default. */
	void SetGravityScale(float InGravityScale) { GravityScale = FMath::Max(0.0f, InGravityScale); }

	/** Set the shooter pawn so collision traces can ignore it. */
	void SetShooterPawn(APawn* InShooter) { ShooterPawn = InShooter; }

	/** Aktiviert/deaktiviert die 2D-Ebenen-Sperre (Y=0) fuer den klassischen 2D-Modus. */
	void Set2DPlaneLock(bool bLock) { bLockTo2DPlane = bLock; }

	/**
	 * Predicted-Flight (Paket C): exakt dieselbe 1/120s-Substep-Physik wie Launch/Tick
	 * (WindVelocity, WindInfluence, GravityScale). Kein Tick noetig — die Methode ist
	 * deterministisch und headless aufrufbar.
	 */
	void PredictTrajectory(const FVector& StartPosition, const FVector& InitialVelocity,
		TArray<FWormTrajectoryPoint>& OutPoints, float MaxTime = 5.0f, float PointSpacing = 0.05f) const;

	UPROPERTY(BlueprintAssignable, Category = "Ballistics")
	FOnProjectileHit OnProjectileHit;

	/** Rendert die PredictTrajectory-Punkte als Sphere-Instanzen (Aim-Mode-Vorschau). */
	void ShowTrajectory(const TArray<FWormTrajectoryPoint>& Points);

	/** Blendet die Trajektorie-Dots aus. */
	void HideTrajectory();

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	bool IsInFlight() const { return bInFlight; }

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	FVector GetCurrentVelocity() const { return CurrentVelocity; }

	UFUNCTION(BlueprintPure, Category = "Ballistics")
	FVector GetCurrentPosition() const { return CurrentPosition; }

	FVector GetWindVelocity() const { return WindVelocity; }

protected:
	/** Instanzierte Spheres fuer die Zielparabel-Darstellung. */
	UPROPERTY(VisibleAnywhere, Category = "Ballistics|Preview")
	TObjectPtr<UInstancedStaticMeshComponent> TrajectoryPreviewComponent;

private:
	void PerformSubstep(float StepTime, const FVector& Gravity, const FVector& Wind);
	void HandleHit(const FHitResult& Hit);

	UPROPERTY(Transient)
	bool bInFlight = false;

	UPROPERTY(Transient)
	FVector CurrentVelocity = FVector::ZeroVector;

	UPROPERTY(Transient)
	FVector CurrentPosition = FVector::ZeroVector;

	FVector WindVelocity = FVector::ZeroVector;
	float WindInfluenceScale = 0.1f;
	float GravityScale = 1.0f;
	bool bLockTo2DPlane = false;

	/** Cached instigator (the shooter) for collision-ignore; set via SetShooterPawn. */
	UPROPERTY(Transient)
	TWeakObjectPtr<APawn> ShooterPawn;

	/** Optionaler World-Ueberschreiber fuer PredictTrajectory (Headless-Tests ohne Owner). */
	UPROPERTY(Transient)
	TWeakObjectPtr<UWorld> PredictWorldOverride;

	static constexpr float SubstepDeltaTime = 1.0f / 120.0f;
};