#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "Weapons/WormBallisticsComponent.h"
#include "WormWeaponToolBase.generated.h"

class AWormProjectileBase;

UCLASS()
class WORMSCORE_API AWormWeaponToolBase : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormWeaponToolBase();

	virtual bool IsSimulationSettled_Implementation() const;

	/** Waffe als aktuell geladen markieren/löschen (Waffen-Cycling auf AWormCharacter). */
	void SetSelected(bool bInSelected) { bSelected = bInSelected; }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	bool IsSelected() const { return bSelected; }

	/**
	 * Feuert ein Projektil mit der uebergebenen Schusskraft (Paket C):
	 * Spawn + Launch mit Basis-Kraft * ChargePower entlang der Direction.
	 */
	void Fire(const FVector& StartLocation, const FVector& Direction, float ChargePower);

protected:
	/** Projectile-Klasse, die diese Waffe abfeuert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	TSubclassOf<AWormProjectileBase> ProjectileClass;

	/** Ballistik-Komponente der Waffe (Muzzle-Position/Velocity-Kontext). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapons")
	TObjectPtr<UWormBallisticsComponent> BallisticsComponent;

	/** True, solange diese Waffe die aktuelle Auswahl des possessenden Wurms ist. */
	bool bSelected = false;
};