#include "UI/WormCombatFeedback.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

AWormCombatFeedback::AWormCombatFeedback()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AWormCombatFeedback::BeginPlay()
{
	Super::BeginPlay();

	// Cache PlayerController (fuer Camera-Shake).
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		CachedPlayerController = PC;
	}
}

void AWormCombatFeedback::SpawnExplosionEffects(const FVector& ImpactPoint, float Intensity)
{
	// Niagara-Partikel spawnen.
	if (ExplosionNiagaraSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			ExplosionNiagaraSystem,
			ImpactPoint,
			FRotator::ZeroRotator,
			FVector(Intensity, Intensity, Intensity),
			true,  // bAutoDestroy
			true,  // bAutoActivate
			ENCPoolMethod::AutoRelease,
			true   // bPreCullCheck
		);
	}

	// Camera-Shake (wenn PlayerController in Reichweite).
	if (ExplosionCameraShake && CachedPlayerController.IsValid())
	{
		const float DistanceToPlayer = FVector::Dist(
			CachedPlayerController->GetFocalLocation(),
			ImpactPoint
		);

		if (DistanceToPlayer <= CameraShakeRadius)
		{
			// Intensitaet skaliert mit Distanz (nah = staerker).
			const float ShakeIntensity = FMath::GetMappedRangeValueClamped(
				FVector2D(0.0f, CameraShakeRadius),
				FVector2D(Intensity, 0.0f),
				DistanceToPlayer
			);

			if (CachedPlayerController->PlayerCameraManager)
			{
				CachedPlayerController->PlayerCameraManager->StartCameraShake(
					ExplosionCameraShake,
					ShakeIntensity
				);
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("CombatFeedback: Explosion FX at %s (Intensity %.2f)"),
		*ImpactPoint.ToString(), Intensity);
}

void AWormCombatFeedback::SpawnDamageNumber(const FVector& WorldLocation, float DamageAmount)
{
	// Delegate feuern (HUD kann Widget spawnen).
	OnDamageNumberSpawned.Broadcast(WorldLocation, DamageAmount);

	UE_LOG(LogTemp, Verbose, TEXT("CombatFeedback: Damage number %f at %s"),
		DamageAmount, *WorldLocation.ToString());
}