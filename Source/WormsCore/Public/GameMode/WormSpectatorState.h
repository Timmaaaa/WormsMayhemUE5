#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "WormSpectatorState.generated.h"

class AWormCharacter;
class AWormProjectileBase;

/**
 * P5.1G: Spectator-Modus für eliminierte Spieler & Join-in-Progress.
 * Wechsel zwischen Freiflug-Kamera, aktivem Wurm und Projektil-Verfolgung.
 */
UENUM(BlueprintType)
enum class EWormSpectatorMode : uint8
{
	FreeFly UMETA(DisplayName = "Free Fly Camera"),
	FollowWorm UMETA(DisplayName = "Follow Active Worm"),
	FollowProjectile UMETA(DisplayName = "Follow Projectile")
};

/**
 * Spectator-PlayerState: wird für eliminierte Spieler gesetzt.
 * Erlaubt Kamera-Wechsel und Re-Join ins Match.
 */
UCLASS()
class WORMSCORE_API AWormSpectatorPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AWormSpectatorPlayerState();

	/** Aktueller Spectator-Modus. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Spectator")
	EWormSpectatorMode SpectatorMode = EWormSpectatorMode::FreeFly;

	/** Obskurter Wurm (FollowWorm-Modus). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Spectator")
	TObjectPtr<AWormCharacter> ObservedWorm;

	/** Obskurtes Projektil (FollowProjectile-Modus). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Spectator")
	TObjectPtr<AWormProjectileBase> ObservedProjectile;

	/** True wenn Spieler als Spectator markiert ist. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Spectator")
	bool bSpectatorActive = false;

	/** Wechselt den Spectator-Modus. */
	void SetSpectatorMode(EWormSpectatorMode NewMode);

	/** Setzt den beobachteten Wurm (nur im FollowWorm-Modus relevant). */
	void SetObservedWorm(AWormCharacter* Worm);

	/** Setzt das beobachtete Projektil (nur im FollowProjectile-Modus relevant). */
	void SetObservedProjectile(AWormProjectileBase* Projectile);

	/** Markiert diesen Spieler als Spectator (eliminiert). */
	void MarkAsSpectator();

	/** Erlaubt Re-Join (nur wenn Team noch Würmer hat). */
	bool CanRejoin() const;
};