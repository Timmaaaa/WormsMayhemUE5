#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "WormAIController.generated.h"

class AWormCharacter;
class UWormBallisticsComponent;

/** AI-Schwierigkeitsstufe (beeinflusst Genauigkeit + Reaktionszeit). */
UENUM()
enum class EAISkillLevel : uint8
{
	Rookie,
	Veteran,
	MayhemMaster
};

/**
 * P2.2: AI-Controller fuer Computer-Gegner.
 *
 * Bewertet Gegner-Würmer nach HP, Höhe, Nähe zu Abgründen/Wasser und Klumpenbildung.
 * Nutzt UWormBallisticsComponent::PredictTrajectory() für iterativen Schussinkel/Schusskraft-Solver
 * unter Berücksichtigung von WindVelocity.
 */
UCLASS()
class WORMSCORE_API AWormAIController : public AController
{
	GENERATED_BODY()

public:
	AWormAIController();

	virtual void Tick(float DeltaTime) override;

	/** Bewertet alle feindlichen Würmer und waehlt das beste Ziel. */
	UFUNCTION(BlueprintCallable, Category = "AI")
	AWormCharacter* SelectBestTarget();

	/** Berechnet Schusswinkel + Schusskraft fuer besten Treffer auf TargetLocation. */
	UFUNCTION(BlueprintCallable, Category = "AI")
	bool CalculateBallistics(const FVector& TargetLocation, FVector& OutInitialVelocity, float& OutChargePower);

	/** Fuehrt einen AI-Zug aus: Ziel waehlen, schiessen. */
	void ExecuteAITurn();

	/** Score eines gegnerischen Wurms (hoeher = besseres Ziel). */
	float EvaluateTargetScore(const AWormCharacter* EnemyWorm) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Difficulty")
	EAISkillLevel SkillLevel = EAISkillLevel::Veteran;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	float TargetingAccuracy = 0.85f; // 0..1, Multiplikator fuer Schussfehler

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	/** Cached: besessener Wurm. */
	UPROPERTY()
	TWeakObjectPtr<AWormCharacter> ControlledWorm;

	/** Cached: Ballistik-Komponente des Wurms (fuer PredictTrajectory). */
	UPROPERTY()
	TWeakObjectPtr<UWormBallisticsComponent> CachedBallistics;

	/** Score: HP des Ziels (niedrig = besser). */
	float ScoreHealth(const AWormCharacter* Worm) const;

	/** Score: Höhe des Ziels (hoch = besser, schwerer zu treffen). */
	float ScoreElevation(const AWormCharacter* Worm) const;

	/** Score: Nähe zu Abgrund/Wasser (nah = besser, Wurm faellt raus). */
	float ScoreHazardProximity(const AWormCharacter* Worm) const;

	/** Score: Klumpenbildung (isoliert = besser, leichteres Ziel). */
	float ScoreClustering(const AWormCharacter* Worm) const;

	/** Skill-basierter Schussfehler (Rookie = gross, Mayhem-Master = klein). */
	FVector ApplySkillBasedError(const FVector& Direction) const;

	// --- P2.2: Bewegung & Gefahrenvermeidung ---

	/** Bewertet sichere Positionen (weg von Minen/Wasser/Abgründen). */
	UFUNCTION(BlueprintCallable, Category = "AI|Movement")
	FVector FindSafePosition() const;

	/** Nutzt Jetpack wenn Wurm in Gefahr (hoch = besser). */
	bool ShouldUseJetpack() const;

	/** Nutzt Ninja-Seil für schnelle Positionierung (Skill-abhängig). */
	bool ShouldUseRope() const;

	/** Bewegt Wurm zu sicherer Position (Input-Action-Trigger). */
	void ExecuteSafeMovement();

	/** Fuehrt komplette AI-Runde aus: Ziel waehlen, sicher bewegen, schiessen. */
	void PerformAITurn();
};