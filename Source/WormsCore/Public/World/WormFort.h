#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WormFort.generated.h"

class AWormCharacter;
class ABoxComponent;
class USphereComponent;
class UStaticMeshComponent;
class UPointLightComponent;

/**
 * Fraktions-Typen für Gegnerische Forts.
 */
UENUM(BlueprintType)
enum class EWormFortFaction : uint8
{
	RostBrigade UMETA(DisplayName = "Rost-Brigade"),
	TiefseeKorsaren UMETA(DisplayName = "Tiefsee-Korsaren"),
	ObsidianGarde UMETA(DisplayName = "Obsidian-Garde")
};

/**
 * P4.2b: Gegnerisches Fort in der OpenWorld.
 * 
 * Merkmale:
 * - Verteidigungsanlagen (Geschütztürme, Minenfelder)
 * - Boss-Wurm (stärkerer Gegner)
 * - Fraktions-Zugehörigkeit (beeinflusst Ästhetik und Bot-Verhalten)
 * - Eroberbar (Flaggen-Wechsel, Schnellreise-Freischaltung)
 */
UCLASS()
class WORMSCORE_API AWormFort : public AActor
{
	GENERATED_BODY()

public:
	AWormFort();

	virtual void Tick(float DeltaSeconds) override;

	/** Fraktions-Zugehörigkeit (Rost-Brigade, Tiefsee-Korsaren, Obsidian-Garde). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort")
	EWormFortFaction Faction = EWormFortFaction::RostBrigade;

	/** Fort-name für UI/Save-Game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort")
	FString FortName = TEXT("Unbenanntes Fort");

	/** Boss-Wurm-Referenz (gespawned bei Initialisierung). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Fort")
	TObjectPtr<AWormCharacter> BossWorm;

	/** Ob Fort erobert wurde (Spieler-Team kontrolliert). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Fort")
	bool bIsCaptured = false;

	/** Trigger-Radius für Proximity-Battle-Mission (P4.2c). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort|Trigger", meta = (ClampMin = "500", ClampMax = "5000"))
	float TriggerRadius = 1500.0f;

	/** XP-Belohnung bei Eroberung. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort|Reward", meta = (ClampMin = "0", ClampMax = "10000"))
	int32 CaptureXPReward = 500;

	/** Währungs-Belohnung bei Eroberung. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort|Reward", meta = (ClampMin = "0", ClampMax = "10000"))
	int32 CaptureCurrencyReward = 100;

	/** Prüft ob Spieler-Trupp im Trigger-Radius ist. */
	UFUNCTION(BlueprintPure, Category = "Fort|Trigger")
	bool IsPlayerSquadInTriggerRange() const;

	/** Markiert Fort als erobert (Flaggen-Wechsel, Progression-Update). */
	UFUNCTION(BlueprintCallable, Category = "Fort")
	void CaptureFort();

	/** Prüft ob Fort erobert wurde. */
	UFUNCTION(BlueprintPure, Category = "Fort")
	bool IsCaptured() const { return bIsCaptured; }

	/** P4.2d: Flaggen-Visual aktualisieren (Spieler-Farbe bei Eroberung). */
	void UpdateFlagVisual();

	/** P4.2d: Schnellreise-Punkt (Position für Fast-Travel nach Eroberung). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort|FastTravel")
	FVector FastTravelPoint = FVector::ZeroVector;

	/** P4.2d: Ist dieser Fort Schnellreise-Punkt? */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Fort|FastTravel")
	bool bIsFastTravelPoint = false;

protected:
	virtual void BeginPlay() override;

	/** Root-Komponente (Static-Mesh für Fort-Visuals). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fort|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> FortMesh;

	/** Sphere-Komponente für Trigger-Radius-Debug-Visualisierung. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fort|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> TriggerSphere;

private:
	/** Spawned Boss-Wurm. */
	void SpawnBossWorm();

	/** Spawned Verteidigungsanlagen (Türme, Minen). */
	void SpawnDefenses();

	/** Wind-Tick (für Ballistik). */
	float WindTickAccumulator = 0.0f;

	/** Flaggen-Mesh (für Eroberungs-Visualisierung). */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> CaptureFlag;
};