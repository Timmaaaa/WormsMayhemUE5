#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "GameMode/WormGameMode.h"
#include "WormHUDWidget.generated.h"

class AWormCharacter;
class UWormTurnStateMachine;
class UWormTurnStateBase;
class UCanvasPanel;
class UTextBlock;
class UProgressBar;

/**
 * Paket E: Delegate-gebundenes Minimal-HUD.
 *
 * Bindet sich ausschliesslich an Delegates von AWormGameMode, UWormTurnStateMachine
 * (OnTurnPhaseChanged) und dem aktiven AWormCharacter (OnDamageTaken/OnDeath) — kein
 * Tick-Polling, keine harte Blueprint-Abhängigkeit. BP-Klassen erben und mit
 * BindWidgetOptional-Widgets + BlueprintNativeEvent-Hooks befüllen.
 */
UCLASS(Blueprintable, HideCategories = "Input")
class WORMSCORE_API UWormHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Bindet alle GameMode-/Turn-/Wurm-Delegates und spiegelt den Initialzustand. */
	void BindToGameMode(AWormGameMode* InGameMode);

	/** Entkoppelt alle Bindings (UnbindFromGameMode; sicher mehrfach aufrufbar). */
	void UnbindFromGameMode();

	/** True wenn ein GameMode gebunden ist (headless tests / BP checks). */
	bool IsBoundToGameMode() const { return BoundGameMode.IsValid(); }

	/** Windvektor des gebundenen GameMode (HUD-Indikator); Zero wenn ungebunden. */
	FVector GetBoundWindVelocity() const
	{
		return BoundGameMode.IsValid() ? BoundGameMode->WindVelocity : FVector::ZeroVector;
	}

	// --- Gespiegelter HUD-State (von BP-Layern via BindWidgetOptional gelesen) ---

	/** Name des aktiven Wurms; leer wenn keiner possessiert ist. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Worm")
	FText ActiveWormName;

	/** Teamindex des aktiven Wurms (-1 wenn keiner aktiv). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Worm")
	int32 ActiveWormTeamIndex = -1;

	/** Aktuelle/maximale HP des aktiven Wurms. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Worm")
	float ActiveWormHealth = 0.0f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Worm")
	float ActiveWormMaxHealth = 0.0f;

	/** Aktuelle Rundenphase (z. B. Worms.Turn.Aim). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Turn")
	FGameplayTag CurrentPhaseTag;

	/** Anzeige-Name der aktiven Waffe; leer wenn keine gerüstet. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Weapon")
	FText EquippedWeaponName;

	/** Schusskraft des aktiven Wurms (0.1..1.0). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Weapon")
	float CurrentChargePower = 1.0f;

	/** Windvektor des GameMode (Richtung + Stärke für HUD-Indikator). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Wind")
	FVector WindVelocity = FVector::ZeroVector;

	/** True wenn das Match beendet ist (alle Würmer eliminiert). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Match")
	bool bMatchEnded = false;

	/** ID des Gewinnerteams (-1 = Unentschieden/keine Entscheidung). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Match")
	int32 WinningTeamIndex = -1;

	/** True wenn der 2D-Modus aktiv ist (P5.3). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|2D")
	bool bIs2DMode = false;

	// --- P1.5: Stream-Modus ---

	/** True wenn Stream-Modus aktiv (Clean-HUD, maskierte Pfade). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Streaming")
	bool bStreamerMode = false;

	/** Kill-Feed-Eintraege (Viewer-Namen wenn Stream-Modus). */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "HUD|Streaming")
	TArray<FString> KillFeedEntries;

	// --- Blueprint-Hooks (BP-Überschreibung, z. B. Widget-Aktualisierung) ---

	/** Wird bei jedem Phasenwechsel der Turn-State-Machine aufgerufen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void HandleTurnPhaseChanged(FGameplayTag OldPhase, FGameplayTag NewPhase);
	virtual void HandleTurnPhaseChanged_Implementation(FGameplayTag OldPhase, FGameplayTag NewPhase);

	/** Wird bei HP-Änderung oder Wurm-Wechsel aufgerufen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void HandleActiveWormChanged(AWormCharacter* NewWorm);
	virtual void HandleActiveWormChanged_Implementation(AWormCharacter* NewWorm);

	/** Wird bei Schusskraft-Änderung aufgerufen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void HandleChargePowerChanged(float NewPower);
	virtual void HandleChargePowerChanged_Implementation(float NewPower);

	/** Wird aufgerufen, wenn das Match endet (Gewinner-Team / Unentschieden). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HUD")
	void HandleMatchEnded(int32 WinnerTeamIndex);
	virtual void HandleMatchEnded_Implementation(int32 WinnerTeamIndex);

	/** Fuegt einen Kill-Feed-Eintrag hinzu (Viewer-Name wenn Stream-Modus). */
	void AddKillFeedEntry(const FString& KillerName, const FString& VictimName);

protected:
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void HandleWormPossessed(AWormCharacter* NewWorm);
	UFUNCTION()
	void HandleTurnPhaseChangedNative(FGameplayTag OldPhase, FGameplayTag NewPhase);
	UFUNCTION()
	void HandleWormDamageTaken(float DamageAmount, AActor* DamageCauser);
	UFUNCTION()
	void HandleWormDeath(AWormCharacter* DeadWorm);

	/** Spiegelt den Zustand des aktiven Wurms (Name/HP/Waffe/Charge). */
	void RefreshActiveWormState();
	void RefreshMatchState();

	UPROPERTY(Transient)
	TWeakObjectPtr<AWormGameMode> BoundGameMode;

	UPROPERTY(Transient)
	TWeakObjectPtr<UWormTurnStateMachine> BoundTurnStateMachine;

	UPROPERTY(Transient)
	TWeakObjectPtr<AWormCharacter> BoundWorm;

	/** Cached: war der bound Worm schon tot? (Death-Binding einmalig auswerten). */
	bool bBoundWormDead = false;

	// --- P5.6: C++-UMG HUD Layout ---
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> CanvasRoot;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TopLeftText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TopCenterText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TopRightText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BottomLeftText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> BottomCenterBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CenterBannerText;
};