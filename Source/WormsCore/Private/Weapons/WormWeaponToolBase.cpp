#include "Weapons/WormWeaponToolBase.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "GameMode/WormGameMode.h"
#include "Engine/World.h"

AWormWeaponToolBase::AWormWeaponToolBase()
{
	PrimaryActorTick.bCanEverTick = false;
	BallisticsComponent = CreateDefaultSubobject<UWormBallisticsComponent>(TEXT("BallisticsComponent"));
}

bool AWormWeaponToolBase::IsSimulationSettled_Implementation() const
{
	return true; // Weapon tool itself doesn't block simulation
}

void AWormWeaponToolBase::Fire(const FVector& StartLocation, const FVector& Direction, float ChargePower)
{
	if (!GetWorld())
	{
		return;
	}

	UClass* ClassToSpawn = ProjectileClass ? ProjectileClass.Get() : AWormProjectileBase::StaticClass();

	const FVector SafeDirection = Direction.GetSafeNormal();
	if (SafeDirection.IsNearlyZero())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWormProjectileBase* Projectile = GetWorld()->SpawnActor<AWormProjectileBase>(
		ClassToSpawn, StartLocation, SafeDirection.Rotation(), SpawnParams);
	if (!Projectile)
	{
		return;
	}

	if (WeaponDefinition && !Projectile->WeaponDefinition)
	{
		Projectile->WeaponDefinition = WeaponDefinition;
	}

	// Schusskraft-Skalierung: Basis-Kraft * aktuelle Charge (0.1..1.0).
	Projectile->LaunchProjectile(SafeDirection * ChargePower);

	// Paket E: Projektil für Kamera-Verfolgung registrieren.
	if (AWormGameMode* GameMode = GetWorld() ? Cast<AWormGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		GameMode->RegisterActiveProjectile(Projectile);
	}

	// Paket E: Audio-/VFX-Hook (BP-Überschreibung für Sound/Effekte).
	OnWeaponFiredNative(StartLocation, ChargePower);
}

void AWormWeaponToolBase::OnWeaponFiredNative_Implementation(const FVector& StartLocation, float ChargePower)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}