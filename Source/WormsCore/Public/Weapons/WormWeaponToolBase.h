#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Turn/IWormSimulationBlocker.h"
#include "Weapons/WormBallisticsComponent.h"
#include "WormWeaponToolBase.generated.h"

class AWormProjectileBase;
class UWormWeaponDefinition;

UCLASS()
class WORMSCORE_API AWormWeaponToolBase : public AActor, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormWeaponToolBase();

	virtual void BeginPlay() override;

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

	/** Anzeige-Name der Waffe (HUD); Fallback auf ActorName. */
	FText GetWeaponDisplayName() const { return DisplayName.IsEmpty() ? FText::FromString(GetActorNameOrLabel()) : DisplayName; }

	/** Paket E: Audio-/VFX-Hook, wenn diese Waffe feuert (BP-Überschreibung). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Weapons")
	void OnWeaponFiredNative(const FVector& StartLocation, float ChargePower);
	virtual void OnWeaponFiredNative_Implementation(const FVector& StartLocation, float ChargePower);

protected:
	/** Anzeige-Name der Waffe (HUD); leer = Actor-Name als Fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	FText DisplayName;

	/** Projectile-Klasse, die diese Waffe abfeuert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	TSubclassOf<AWormProjectileBase> ProjectileClass;

	/** Ballistik-Komponente der Waffe (Muzzle-Position/Velocity-Kontext). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapons")
	TObjectPtr<UWormBallisticsComponent> BallisticsComponent;

	/** True, solange diese Waffe die aktuelle Auswahl des possessenden Wurms ist. */
	bool bSelected = false;

public:
	/** P5.2: Weapon-Definition-Referenz (für AmmoCount). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapons")
	TObjectPtr<UWormWeaponDefinition> WeaponDefinition;

	/** Setzt die Weapon-Definition (Headless-Tests). */
	void SetWeaponDefinitionForTest(UWormWeaponDefinition* InDef) { WeaponDefinition = InDef; }
};