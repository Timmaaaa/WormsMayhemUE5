#include "Weapons/WormWeaponToolBase.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "Weapons/WormWeaponDefinition.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Movement/WormCharacter.h"
#include "Engine/World.h"
#include "Components/PrimitiveComponent.h"

AWormWeaponToolBase::AWormWeaponToolBase()
{
	PrimaryActorTick.bCanEverTick = false;

	BallisticsComponent = CreateDefaultSubobject<UWormBallisticsComponent>(TEXT("BallisticsComponent"));
	// Root ist ein reines SceneComponent (keine Primitive) — keine Kollision.
	SetRootComponent(BallisticsComponent);
}

void AWormWeaponToolBase::BeginPlay()
{
	Super::BeginPlay();

	// Blocker 1: BP-Kind-Klassen koennen weitere StaticMeshComponents anhaengen
	// (Waffen-Meshes). Alle Kind-Primitives ohne Kollision-Sinn abschalten,
	// damit nur die Character-Kapsel Kollision hat.
	TArray<UPrimitiveComponent*> ChildPrims;
	GetComponents(ChildPrims);
	for (UPrimitiveComponent* Prim : ChildPrims)
	{
		if (!Prim)
		{
			continue;
		}
		Prim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Prim->SetCollisionResponseToAllChannels(ECR_Ignore);
		Prim->SetGenerateOverlapEvents(false);
	}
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

	// P2.4: Echtzeit-Modus — Cooldown prüfen.
	if (AWormGameMode* GameMode = GetWorld() ? Cast<AWormGameMode>(GetWorld()->GetAuthGameMode()) : nullptr)
	{
		if (GameMode->bIsRealTimeModeActive && WeaponDefinition && WeaponDefinition->CooldownSeconds > 0.0f)
		{
			if (AWormCharacter* ShooterCharacter = Cast<AWormCharacter>(GetInstigator()))
			{
				float CooldownMultiplier = GameMode->ActiveScheme ? GameMode->ActiveScheme->WeaponCooldownMultiplier : 1.0f;
				float CooldownEnd = GameMode->GetWorld()->TimeSeconds + WeaponDefinition->CooldownSeconds * CooldownMultiplier;
				GameMode->WeaponCooldownByWorm.Add(ShooterCharacter, CooldownEnd);
			}
		}
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Muzzle offset: spawn the projectile slightly forward of the firing position
	// so it clears the shooter's capsule and the weapon mesh.
	const FVector MuzzleOffset = StartLocation + SafeDirection * 50.0f;

	AWormProjectileBase* Projectile = GetWorld()->SpawnActor<AWormProjectileBase>(
		ClassToSpawn, MuzzleOffset, SafeDirection.Rotation(), SpawnParams);
	if (!Projectile)
	{
		return;
	}

	// Set the shooter so the ballistics component can ignore it in collision traces.
	if (APawn* ShooterPawn = Cast<APawn>(GetInstigator()))
	{
		// BallisticsComponent is protected; use the public LaunchProjectile path
		// which will be called next, and set the shooter via the projectile's public interface.
		// We access it through the component that was already created in the constructor.
		Projectile->SetShooterForTrajectory(ShooterPawn);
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