#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "InputActionValue.h"
#include "Turn/IWormSimulationBlocker.h"
#include "WormCharacter.generated.h"

class UWormMovementComponent;
class UWormRopeComponent;
class UWormTurnStateMachine;
class UWormWeaponToolBase;
class UWormInputConfig;
class UWormBallisticsComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageTaken, float, DamageAmount, AActor*, DamageCauser);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeath, AWormCharacter*, DeadWorm);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnDeathNative, AWormCharacter*);

/** Aktiver Statuseffekt eines Wurms (z. B. Gift-DoT, Feuer). */
USTRUCT(BlueprintType)
struct WORMSCORE_API FWormActiveStatus
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FGameplayTag StatusTag;

	/** Restdauer in Sekunden; wird in TurnEnd-State abgebaut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RemainingDuration = 0.0f;

	/** DoT-Schaden pro TurnEnd-Tick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TickDamage = 0.0f;
};

UCLASS()
class WORMSCORE_API AWormCharacter : public ACharacter, public IWormSimulationBlocker
{
	GENERATED_BODY()

public:
	AWormCharacter(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float Health = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team")
	int32 TeamIndex = 0;

	/** Solange true: Wurm wurde weggeschleudert, Simulation nicht settled. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Knockback")
	bool bIsKnockedBack = false;

	/** True while the character is in MOVE_Falling (set from Tick; test hook available). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Knockback")
	bool bIsFalling = false;

	/** Current fall damage multiplier; wired from AWormGameMode's ActiveScheme. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Health")
	float FallDamageMultiplier = 1.0f;

	// --- Paket C: Input, Waffen-Cycling, Schusskraft, Gadgets ---

	/** Input-Konfiguration (Mapping-Kontexte + Actions); wird in PossessedBy verdrahtet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Input")
	TObjectPtr<UWormInputConfig> InputConfig;

	/** Waffen-Cycling: geladene Waffen-Reihenfolge (aktuelle Waffe an Index 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Weapons")
	TArray<TObjectPtr<AWormWeaponToolBase>> WeaponInventory;

	/** Standard-Waffe, die in PossessedBy geladen wird, wenn keine Inventory-Konfiguration vorliegt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Weapons")
	TSubclassOf<AWormWeaponToolBase> DefaultWeaponClass;

	/** Aktuelle Schusskraft (0.1..1.0); laedt sich waehrend ChargeFireAction. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Weapons")
	float CurrentChargePower = 1.0f;

	// WASD-Bypass: Input-Vektor wird in HandleMove gespeichert und im Tick
	// direkt auf Velocity angewendet, wenn Grounded-Probe Boden erkennt
	// (CMC FindFloor kann Voxel-Terrain nicht erkennen → keine Acceleration).
	FVector CachedMoveInput = FVector::ZeroVector;

	// Zeitstempel des letzten Move-Inputs; wird genutzt, um CachedMoveInput
	// nach kurzer Inaktivität (0.1s) automatisch zu nullen.
	float LastMoveInputTime = -1.0f;

	/** Schusskraft pro Sekunde Halten (0.1 -> 1.0 in 1/ChargeRate Sekunden). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Weapons")
	float ChargeRate = 0.75f;

	/** Basis-Trefferkraft 100%-Schuss (Skalierung: CurrentChargePower). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Weapons")
	float BaseFireForce = 3000.0f;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Weapons")
	FOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDeath OnDeath;

	/** Native (non-dynamic) death delegate for C++/test listeners. */
	FOnDeathNative OnDeathNative;

	/** Fired when fall damage dealt; GameMode uses it to abort the player's turn. */
	UPROPERTY(BlueprintAssignable, Category = "Worms|Health")
	FOnDamageTaken OnFallDamage;

	// --- Paket E: Audio-/VFX-Game-Feel-Hooks (BlueprintNativeEvent; BP-Überschreibung) ---

	/** Wird ausgelöst, wenn der possessende Wurm seine Waffe abfeuert. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Worms|Audio")
	void OnWeaponFiredNative(AActor* FiredWeapon, float ChargePower);
	virtual void OnWeaponFiredNative_Implementation(AActor* FiredWeapon, float ChargePower);

	/** Wird ausgelöst, wenn das Ninja-Seil an Geometrie anschlägt (Anchor gesetzt). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Worms|Audio")
	void OnRopeAttachedNative(const FVector& AnchorLocation);
	virtual void OnRopeAttachedNative_Implementation(const FVector& AnchorLocation);

	/** Wird ausgelöst, wenn der Wurm Schaden nimmt (HUD-/Audio-Feedback). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Worms|Audio")
	void OnWormDamagedNative(float DamageAmount, AActor* DamageCauser);
	virtual void OnWormDamagedNative_Implementation(float DamageAmount, AActor* DamageCauser);

	// --- Section D: Taunt-/Voicebank-Rad ---

	/** Voicebank-ID des Wurms (aus ausgerüstetem Cosmetic; wird von GameMode gesetzt). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|Voice")
	FString EquippedVoicebankId;

	/** Spielt einen Taunt-Sound ab (via Voicebank oder Fallback). */
	UFUNCTION(BlueprintCallable, Category = "Worms|Voice")
	void PlayTauntSound(const FString& EventTag);

	/** Reset des Aim-Modus (z. B. bei Zugwechsel/UnPossessed; Kamera-Reset). */
	UFUNCTION(BlueprintCallable, Category = "Worms|Camera")
	void ResetAimMode();

	// --- P5.3: 2D-Modus ---

	/** Aktiviert/deaktiviert den 2D-Plane-Lock fuer diesen Wurm. */
	UFUNCTION(BlueprintCallable, Category = "Worms|2D")
	void Set2DModeEnabled(bool bEnabled);

	/** True, solange der 2D-Plane-Lock aktiv ist. */
	UFUNCTION(BlueprintPure, Category = "Worms|2D")
	bool Is2DModeEnabled() const { return b2DModeEnabled; }

	/** Y-Koordinate der 2D-Spiellebene (wird bei Set2DModeEnabled uebernommen). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Worms|2D")
	float PlaneY = 0.0f;

	/** Klassischer Backflip: Aufwaerts-Impuls + 360-Grad-Pitch-Rotation ueber die X-Achse. */
	UFUNCTION(BlueprintCallable, Category = "Worms|2D")
	void DoBackflip();

	UFUNCTION(BlueprintCallable, Category = "Worms|Health")
	void ApplyDamage(float Damage, AActor* DamageCauser = nullptr);

	/** Heilt den Wurm (positiver Wert); capped bei MaxHealth. */
	UFUNCTION(BlueprintCallable, Category = "Worms|Health")
	void Heal(float HealthAmount);

	void EquipWeapon(AActor* WeaponActor);

	UFUNCTION(BlueprintPure, Category = "Worms")
	AActor* GetEquippedWeapon() const { return EquippedWeapon; }

	UFUNCTION(BlueprintCallable, Category = "Worms|Camera")
	void SetAimMode(bool bInAimMode);

	UFUNCTION(BlueprintPure, Category = "Worms|Camera")
	bool IsAimMode() const { return bAimMode; }

	/** Applies radial damage + launch impulse from an explosion at ImpactPoint. */
	void ApplyKnockbackExplosion(const FVector& ImpactPoint, float KnockbackForce, float Damage);

	/** Applies a status effect (e.g. poison DoT) evaluated at TurnEnd. */
	void ApplyStatusEffect(const FGameplayTag& StatusTag, float Duration, float TickDamage);

	/** Called by UWormTurnStateTurnEnd; applies DoT damage and ticks durations down. */
	void ProcessStatusEffects();

	UFUNCTION(BlueprintPure, Category = "Worms|Status")
	bool HasActiveStatus(const FGameplayTag& StatusTag) const;

	UFUNCTION(BlueprintPure, Category = "Worms|Status")
	float GetStatusRemainingDuration(const FGameplayTag& StatusTag) const;

	// --- P3.1: Meta-Progression Perk Effects ---

	/** Wendet die Effekte des ausgerüsteten Perks auf den Wurm an (MaxHP, FallDamage, etc.). */
	void ApplyPerkEffects(class UWormPerkAsset* Perk);

	// --- Paket C: Input-Gating, Waffen-Cycling, Schusskraft, Gadgets ---

	/**
	 * Kopelt die Input-Freigabe an die aktuelle Phase der Turn-State-Machine:
	 * PlayerControl (Worms.Turn.Aim) = voll, Retreat = nur Bewegung/Gadgets,
	 * alle anderen Phasen = gesperrt.
	 */
	void SetTurnInputEnabled(bool bInFull, bool bInMovementOnly);

	UFUNCTION(BlueprintPure, Category = "Worms|Input")
	bool CanUseFullInput() const { return bFullInputEnabled; }

	UFUNCTION(BlueprintPure, Category = "Worms|Input")
	bool CanUseMovementInput() const { return bMovementInputEnabled; }

	/** Setzt die Input-Freigabe direkt (Headless-Tests, ohne Turn-State-Machine). */
	void SetInputEnabledForTest(bool bInFull, bool bInMovementOnly) { SetTurnInputEnabled(bInFull, bInMovementOnly); }

	/** Cycle zur naechsten Waffe im WeaponInventory; ruestet sie aus. */
	UFUNCTION(BlueprintCallable, Category = "Worms|Weapons")
	void CycleWeapon();

	/** Aktuelle Waffe aus dem Inventory (Index 0 nach Cycling) oder nullptr. */
	UFUNCTION(BlueprintPure, Category = "Worms|Weapons")
	AWormWeaponToolBase* GetSelectedWeapon() const { return SelectedWeapon; }

	/** Lade-State der Schusskraft-Action; in Tick auf CurrentChargePower anwenden. */
	void ChargeFireStarted();
	void ChargeFireCompleted();

	/** CurrentChargePower direkt setzen (Headless-Tests); clamp auf 0.1..1.0. */
	void SetChargePowerForTest(float Power) { CurrentChargePower = FMath::Clamp(Power, 0.1f, 1.0f); }

	/** HUD-Lesezugriff auf die geladene Waffe (Paket E). */
	UFUNCTION(BlueprintPure, Category = "Worms|Weapons")
	AWormWeaponToolBase* GetSelectedWeaponPublic() const { return SelectedWeapon; }

	/** CurrentChargePower-Änderungs-Hook (HUD-Charge-Balken; BP-Überschreibung). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Worms|Weapons")
	void OnChargePowerChangedNative(float NewPower);
	virtual void OnChargePowerChangedNative_Implementation(float NewPower);

	/** Startet den Fallschirm (PeakFallSpeed-Reset); nur wahlender Treffer-Effekt. */
	void ActivateParachute();
	void DeactivateParachute();

	virtual bool IsSimulationSettled_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PostInitializeComponents() override;
	virtual void PawnClientRestart() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	// --- Test-Hooks (headless Automation; Tick/Physik in Testwelten nicht antreibbar) ---
public:
	void SetPeakFallSpeedForTest(float Speed) { PeakFallSpeed = Speed; }
	void SetFallingForTest(bool bInFalling) { bFalling = bInFalling; bIsFalling = bInFalling; }
	void TriggerLandedForTest() { ProcessFallDamage(); }
	void CheckKillZForTest() { if (GetActorLocation().Z < KillZ) { Health = 0.0f; Die(this); } }
	void FireRopeForTest(const FVector& TargetLocation);
	void DetachRopeForTest();
	void AdjustRopeLengthForTest(float NewLength);
	void ToggleJetpackForTest();

	/** P1.3: Sensitivitaets-Werte vom Settings-Subsystem setzen. */
	void SetLookSensitivityForTest(float InSensitivity, bool bInInvertY)
	{
		LookSensitivityMultiplier = InSensitivity;
		bInvertLookY = bInInvertY;
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Aim")
	float AimPitch = 0.0f;

	/** P2.2: Public access for AI controller. */
	UWormBallisticsComponent* GetBallisticsComponent() const { return BallisticsComponent; }

	/** Last actor that dealt damage (for killcam attribution). */
	UPROPERTY(BlueprintReadOnly, Category = "Worms|Combat")
	TObjectPtr<AActor> LastDamager = nullptr;

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Movement")
	TObjectPtr<UWormRopeComponent> RopeComponent;

	/** Greybox-Koerper (P5.1: sichtbare Kapsel + Richtungs-Zylinder). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Greybox")
	TObjectPtr<UStaticMeshComponent> GreyboxMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Greybox")
	TObjectPtr<UStaticMeshComponent> GreyboxNose;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> AimCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Worms|Ballistics")
	TObjectPtr<UWormBallisticsComponent> BallisticsComponent;

private:
	void ProcessFallDamage();
	void Die(AActor* DamageCauser);
	void ToggleAimMode();

	bool bAimMode = false;

	/** P5.3: 2D-Plane-Lock aktiv (Y wird auf PlaneY geclampt, Wind.Y=0). */
	bool b2DModeEnabled = false;

	/** P5.3: Fortschritts-Rotator des Backflips (Pitch-Umdrehung). */
	float BackflipRotation = 0.0f;

	/** P5.3: True, solange ein Backflip laeuft. */
	bool bBackflipping = false;

	UPROPERTY()
	TObjectPtr<AActor> EquippedWeapon;

	// --- Paket C: Input-Gating / Cycling / Charge / Gadgets ---

	/** Input-Handler (an UEnhancedInputComponent gebunden; Axis-Signatur: FInputActionValue). */
	void HandleAimToggle();
	void HandleWeaponCycle();
	void HandleChargeFireStarted();
	void HandleChargeFireCompleted();
	void HandleFireRope();
	void HandleRopeLengthAdjust(const FInputActionValue& Value);
	void HandleDetachRope();
	void HandleJetpack();
	void HandleParachute();
	void HandleSkipTurn();
	void HandleBugReport();

	/** Wendet die Input-Gates auf Action-Ebene an; true wenn die Action erlaubt ist. */
	bool IsActionAllowed(bool bRequiresFullInput) const;

public:
	/** Liest die aktuelle Turn-Phase und setzt die Input-Freigabe (pro Tick / nach Phase-Wechsel). */
	void RefreshTurnInputGating();

	/** Input-Handler (public fuer Automation-Tests und EnhancedInput-Binding). */
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleJump();
	void UpdateAimTrajectoryPreview();

	/** Stellt WASD-Mappings (Swizzle YXZ / Negate) auf einem transienten Runtime-IMC her.
	 *  Asset-IMCs koennen Modifier ueber Python-Tools verlieren (Kopie-Referenz bei map_key);
	 *  C++-Runtime-Mapping ist die autoritative WASD-Quelle (Fallback, falls Assets
	 *  weder repariert noch zur Laufzeit saniert werden koennen). */
	UInputMappingContext* EnsureRuntimeMoveIMC();
	/** True, wenn W/A/S/D auf dem IMC mit korrektiven Moddifiern gemappt sind:
	 *  W=Swizzle YXZ (ohne Negate), S=Swizzle YXZ+Negate, A=Negate (ohne Swizzle),
	 *  D=plain (kein Swizzle/Negate). Strenge Pruefung fuer Sanitize-or-Fallback. */
	bool IsMoveIMCSanitized(const UInputMappingContext* IMC) const;

private:

	/** MappingContexts des possessenden Controllers (Hot-Seat: Add/Remove symmetrisch). */
	void ApplyInputMappingContexts(bool bAttach);
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputMappingContext>> ActiveMappingContexts;

	/** Transienter Runtime-IMC (pro Character); wird in ApplyInputMappingContexts attached. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> RuntimeMoveIMC;

	/** Saniert ein Asset-IMC zur Laufzeit: traegt fehlende Swizzle/Negate-Modifier nach.
	 *  bAddMoveKeysIfMissing: fehlende WASD-Keys ergaenzen (nur Default-Kontext;
	 *  Aim/NinjaRope duerfen kein WASD haben — Kontexte werden simultan attached,
	 *  ueberlappende Keys wuerden Input verdoppeln). */
	void SanitizeMoveIMC(UInputMappingContext* IMC, bool bAddMoveKeysIfMissing);

	UPROPERTY(Transient)
	TObjectPtr<AWormWeaponToolBase> SelectedWeapon;

	bool bChargingFire = false;
	bool bFullInputEnabled = false;
	bool bMovementInputEnabled = false;

	/** Zuletzt gebroadcasteter Charge-Wert (Dedupe für HUD-Hook in Tick). */
	float LastChargePower = -1.0f;

	/** MappingContext-Add-Flag: nur entladen, wenn PossessedBy contexts attached hat. */
	bool bMappingContextsAttached = false;

	/** Turn-State-Machine-Cache (Invalidation bei Phasenwechsel). */
	mutable TWeakObjectPtr<UWormTurnStateMachine> CachedTurnStateMachine;

	/** Cache des GameMode-Zugriffs (PossessedBy/UnPossessed fuellen/leeren den Cache). */
	mutable TWeakObjectPtr<AGameModeBase> CachedGameMode;

	float LastFallZ = 0.0f;
	float FallStartZ = 0.0f;

	/** P1.3: Maus-Empfindlichkeit fuer HandleLook (vom Settings-Subsystem gepflegt). */
	float LookSensitivityMultiplier = 1.0f;

	/** P1.3: Y-Achse invertieren (vom Settings-Subsystem gepflegt). */
	bool bInvertLookY = false;

	// --- P5.1A: Replicated Movement/Aim State ---

	/** Replicierter AimPitch (Pitch-Winkel fuer Zielen; -85..85). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_AimPitch)
	float ReplicatedAimPitch = 0.0f;

	/** Replicierter Jetpack-Status. */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_JetpackActive)
	bool ReplicatedJetpackActive = false;

	/** Replicierter Parachute-Status. */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_ParachuteActive)
	bool ReplicatedParachuteActive = false;

	/** Replicierter Rope-Anchor (FVector). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_RopeAnchor)
	FVector ReplicatedRopeAnchor = FVector::ZeroVector;

	/** Replicierter Rope-Length. */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_RopeLength)
	float ReplicatedRopeLength = 0.0f;

	/** Replicated Move-Input-X (vorwaerts/rueckwaerts; -1..1). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_MoveInputX)
	float ReplicatedMoveInputX = 0.0f;

	/** Replicated Move-Input-Y (links/rechts; -1..1). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_MoveInputY)
	float ReplicatedMoveInputY = 0.0f;

	/** Replicated Actor-Location (fuer Client-Side-Prediction-Base). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_ReplicatedLocation)
	FVector ReplicatedActorLocation = FVector::ZeroVector;

	/** Replicated Actor-Rotation-Yaw (fuer Client-Side-Prediction-Base). */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_ReplicatedYaw)
	float ReplicatedActorYaw = 0.0f;

	/** Replicated Actor-Rotation-Pitch. */
	UPROPERTY(Transient, ReplicatedUsing=OnRep_ReplicatedPitch)
	float ReplicatedActorPitch = 0.0f;

	// --- P5.1A: Public accessors for test/automation ---
public:
	float GetReplicatedAimPitch() const { return ReplicatedAimPitch; }
	bool GetReplicatedJetpackActive() const { return ReplicatedJetpackActive; }
	bool GetReplicatedParachuteActive() const { return ReplicatedParachuteActive; }
	FVector GetReplicatedRopeAnchor() const { return ReplicatedRopeAnchor; }
	float GetReplicatedRopeLength() const { return ReplicatedRopeLength; }
	float GetReplicatedMoveInputX() const { return ReplicatedMoveInputX; }
	float GetReplicatedMoveInputY() const { return ReplicatedMoveInputY; }
	void SetReplicatedAimPitchForTest(float Pitch) { ReplicatedAimPitch = Pitch; }
	void SetReplicatedMoveInputXForTest(float X) { ReplicatedMoveInputX = X; }
	void SetReplicatedMoveInputYForTest(float Y) { ReplicatedMoveInputY = Y; }
	void SyncMovementStateForTest() { SyncMovementStateToClients(); }

private:

	UFUNCTION()
	void OnRep_AimPitch();
	UFUNCTION()
	void OnRep_JetpackActive();
	UFUNCTION()
	void OnRep_ParachuteActive();
	UFUNCTION()
	void OnRep_RopeAnchor();
	UFUNCTION()
	void OnRep_RopeLength();
	UFUNCTION()
	void OnRep_MoveInputX();
	UFUNCTION()
	void OnRep_MoveInputY();
	UFUNCTION()
	void OnRep_ReplicatedLocation();
	UFUNCTION()
	void OnRep_ReplicatedYaw();
	UFUNCTION()
	void OnRep_ReplicatedPitch();

	/** Server-seitig: Sync Movement-Status an alle Clients. */
	void SyncMovementStateToClients();

	bool bFalling = false;

	/** Maximum downward speed observed during the current fall (cm/s). */
	float PeakFallSpeed = 0.0f;

	/** Minimum peak fall speed that causes damage (cm/s). */
	float SafeFallSpeed = 850.0f;

	/** Out-of-bounds kill plane; worms below this Z are eliminated. */
	float KillZ = -500.0f;

	/** Blocker 2 (WASD-Fix): 0.5s-Getakteter Diagnose-Timer fuer Tick(). */
	float DiagTickTimer = 0.0f;

	/** Active status effects, ticked down at TurnEnd. */
	UPROPERTY()
	TArray<FWormActiveStatus> ActiveStatuses;
};