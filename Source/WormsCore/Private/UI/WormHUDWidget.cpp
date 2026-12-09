#include "UI/WormHUDWidget.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "Turn/WormTurnStateMachine.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Settings/WormSettingsSubsystem.h"
#include "Engine/GameInstance.h"

void UWormHUDWidget::BindToGameMode(AWormGameMode* InGameMode)
{
	if (!InGameMode || BoundGameMode.Get() == InGameMode)
	{
		return;
	}

	UnbindFromGameMode();

	BoundGameMode = InGameMode;

	// Turn-Phasen: Phase-Tag spiegeln + BP-Hook.
	if (UWormTurnStateMachine* Machine = InGameMode->GetTurnStateMachine())
	{
		BoundTurnStateMachine = Machine;
		Machine->OnTurnPhaseChanged.AddDynamic(this, &UWormHUDWidget::HandleTurnPhaseChangedNative);
		CurrentPhaseTag = Machine->GetCurrentPhaseTag();
	}

	InGameMode->OnWormPossessed.AddDynamic(this, &UWormHUDWidget::HandleWormPossessed);

	// Initialzustand spiegeln (Wind + Match-Ender-Check + aktiver Wurm + 2D-Flag + Stream-Modus).
	WindVelocity = InGameMode->WindVelocity;
	bIs2DMode = InGameMode->bIs2DModeActive;

	// P1.5: Stream-Modus-Status vom Settings-Subsystem lesen (via WorldContext).
	if (const UWorld* World = InGameMode->GetWorld(); World)
	{
		if (UGameInstance* GI = World->GetGameInstance(); GI)
		{
			if (const UWormSettingsSubsystem* Settings = GI->GetSubsystem<UWormSettingsSubsystem>())
			{
				bStreamerMode = Settings->IsStreamerModeEnabled();
			}
		}
	}

	RefreshMatchState();
	HandleWormPossessed(InGameMode->GetActiveWorm());

	UE_LOG(LogTemp, Log, TEXT("UWormHUDWidget: an GameMode gebunden"));
}

void UWormHUDWidget::UnbindFromGameMode()
{
	if (UWormTurnStateMachine* Machine = BoundTurnStateMachine.Get())
	{
		Machine->OnTurnPhaseChanged.RemoveDynamic(this, &UWormHUDWidget::HandleTurnPhaseChangedNative);
	}

	if (AWormGameMode* GameMode = BoundGameMode.Get())
	{
		GameMode->OnWormPossessed.RemoveDynamic(this, &UWormHUDWidget::HandleWormPossessed);
	}

	if (AWormCharacter* Worm = BoundWorm.Get())
	{
		Worm->OnDamageTaken.RemoveDynamic(this, &UWormHUDWidget::HandleWormDamageTaken);
		Worm->OnDeath.RemoveDynamic(this, &UWormHUDWidget::HandleWormDeath);
	}

	BoundGameMode.Reset();
	BoundTurnStateMachine.Reset();
	BoundWorm.Reset();
	bBoundWormDead = false;
}

void UWormHUDWidget::NativeDestruct()
{
	UnbindFromGameMode();
	Super::NativeDestruct();
}

void UWormHUDWidget::HandleWormPossessed(AWormCharacter* NewWorm)
{
	// Altes Wurm-Binding sauber lösen (Hot-Seat).
	if (AWormCharacter* OldWorm = BoundWorm.Get())
	{
		OldWorm->OnDamageTaken.RemoveDynamic(this, &UWormHUDWidget::HandleWormDamageTaken);
		OldWorm->OnDeath.RemoveDynamic(this, &UWormHUDWidget::HandleWormDeath);
	}

	BoundWorm = NewWorm;
	bBoundWormDead = false;

	if (NewWorm)
	{
		NewWorm->OnDamageTaken.AddDynamic(this, &UWormHUDWidget::HandleWormDamageTaken);
		NewWorm->OnDeath.AddDynamic(this, &UWormHUDWidget::HandleWormDeath);
	}

	RefreshActiveWormState();
	HandleActiveWormChanged(NewWorm);
}

void UWormHUDWidget::HandleTurnPhaseChangedNative(FGameplayTag OldPhase, FGameplayTag NewPhase)
{
	CurrentPhaseTag = NewPhase;
	HandleTurnPhaseChanged(OldPhase, NewPhase);
}

void UWormHUDWidget::HandleWormDamageTaken(float DamageAmount, AActor* DamageCauser)
{
	// HP-Spiegelung nur für den gebundenen (aktiven) Wurm.
	if (AWormCharacter* Worm = BoundWorm.Get())
	{
		if (Worm->GetController() && Worm->GetController()->IsPlayerController())
		{
			RefreshActiveWormState();
		}
	}
}

void UWormHUDWidget::HandleWormDeath(AWormCharacter* DeadWorm)
{
	if (BoundWorm.Get() == DeadWorm)
	{
		bBoundWormDead = true;
		RefreshActiveWormState();
		RefreshMatchState();

		// P1.5: Kill-Feed-Eintrag (Viewer-Name wenn Stream-Modus).
		if (bStreamerMode)
		{
			const FString VictimName = DeadWorm ? DeadWorm->GetName() : TEXT("Unknown");
			AddKillFeedEntry(TEXT("System"), VictimName);
		}
	}
}

void UWormHUDWidget::AddKillFeedEntry(const FString& KillerName, const FString& VictimName)
{
	const FString Entry = FString::Printf(TEXT("%s eliminated %s"), *KillerName, *VictimName);
	KillFeedEntries.Add(Entry);

	// Behalte maximal 5 Eintraege.
	if (KillFeedEntries.Num() > 5)
	{
		KillFeedEntries.RemoveAt(0);
	}
}

void UWormHUDWidget::RefreshActiveWormState()
{
	AWormCharacter* Worm = BoundWorm.Get();
	if (!Worm)
	{
		ActiveWormName = FText::GetEmpty();
		ActiveWormTeamIndex = -1;
		ActiveWormHealth = 0.0f;
		ActiveWormMaxHealth = 0.0f;
		EquippedWeaponName = FText::GetEmpty();
		CurrentChargePower = 1.0f;
		return;
	}

	ActiveWormName = FText::FromString(Worm->GetName());
	ActiveWormTeamIndex = Worm->TeamIndex;
	ActiveWormHealth = bBoundWormDead ? 0.0f : Worm->Health;
	ActiveWormMaxHealth = Worm->MaxHealth;
	CurrentChargePower = Worm->CurrentChargePower;

	if (const AWormWeaponToolBase* Weapon = Worm->GetSelectedWeapon())
	{
		EquippedWeaponName = Weapon->GetWeaponDisplayName();
	}
	else
	{
		EquippedWeaponName = FText::GetEmpty();
	}
}

void UWormHUDWidget::RefreshMatchState()
{
	const AWormGameMode* GameMode = BoundGameMode.Get();
	if (!GameMode)
	{
		bMatchEnded = false;
		WinningTeamIndex = -1;
		return;
	}

	const bool bEnded = GameMode->AreAllWormsEliminated();
	bMatchEnded = bEnded;

	if (bEnded)
	{
		// Sieger = Team mit überlebenden Würmen; beide leer = Unentschieden.
		const int32 Team0Alive = GameMode->GetTeamQueueSize(0);
		const int32 Team1Alive = GameMode->GetTeamQueueSize(1);
		WinningTeamIndex = (Team0Alive > 0 && Team1Alive == 0) ? 0
			: (Team1Alive > 0 && Team0Alive == 0) ? 1
			: -1;

		HandleMatchEnded(WinningTeamIndex);
	}
}

void UWormHUDWidget::HandleTurnPhaseChanged_Implementation(FGameplayTag OldPhase, FGameplayTag NewPhase)
{
	// Default: nichts (BP-Klassen überschreiben für Widget-Updates).
}

void UWormHUDWidget::HandleActiveWormChanged_Implementation(AWormCharacter* NewWorm)
{
	// Default: nichts (BP-Klassen überschreiben für Widget-Updates).
}

void UWormHUDWidget::HandleChargePowerChanged_Implementation(float NewPower)
{
	// Default: nichts (BP-Klassen überschreiben für Widget-Updates).
}

void UWormHUDWidget::HandleMatchEnded_Implementation(int32 WinnerTeamIndex)
{
	// Default: nichts (BP-Klassen überschreiben für Widget-Updates).
}