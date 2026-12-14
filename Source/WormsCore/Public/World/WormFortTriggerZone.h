#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "WormFortTriggerZone.generated.h"

class AWormFort;
class UBoxComponent;
class UWormProgressionSubsystem;

/**
 * P4.2c: Proximity-Triggered Battle-Mission.
 *
 * Merkmale:
 * - Trigger-Zone um ein gegnerisches Fort.
 * - Missions-Overlay (Fraktion, Gefahrenstufe, Belohnungen).
 * - Nahtloser Wechsel ins taktische Kampf-Level.
 */
UCLASS()
class WORMSCORE_API AWormFortTriggerZone : public AVolume
{
	GENERATED_BODY()

public:
	AWormFortTriggerZone();

	/** Referenz zum Fort, das verteidigt wird. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fort")
	TObjectPtr<AWormFort> AssociatedFort;

	/** Box-Komponente für den Trigger. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fort|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> TriggerBox;

protected:
	virtual void BeginPlay() override;

	/** Called when an actor overlaps the trigger volume. */
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	/** Spawnt das Missions-Overlay-Widget. */
	void ShowMissionOverlay();

	/** Startet die Belagerung (Level-Wechsel). */
	void StartSiegeBattle();
};