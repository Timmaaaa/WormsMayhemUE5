#include "UI/WormHUDWidget.h"
#include "GameMode/WormGameMode.h"
#include "Movement/WormCharacter.h"
#include "Turn/WormTurnStateMachine.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Settings/WormSettingsSubsystem.h"
#include "Engine/GameInstance.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"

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

	// P5.6: Wind im Top-Right anzeigen.
	if (TopRightText && BoundGameMode.IsValid())
	{
		const FVector Wind = BoundGameMode->WindVelocity;
		const float WindStrength = Wind.Size() / 100.0f; // Normalisiert auf 0–1+.
		const int32 ArrowCount = FMath::Clamp(FMath::RoundToInt(WindStrength * 5.0f), 0, 5);
		const FString Arrows = FString::ChrN(ArrowCount, TEXT('>'));
		TopRightText->SetText(FText::FromString(FString::Printf(TEXT("Wind: %s %.0f%%"), *Arrows, WindStrength * 100.0f)));
	}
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

	// P5.6: C++-UMG-Widgets aktualisieren.
	if (TopLeftText)
	{
		TopLeftText->SetText(FText::FromString(FString::Printf(TEXT("Team %d - %s | HP: %.0f/%.0f"),
			ActiveWormTeamIndex, *ActiveWormName.ToString(), ActiveWormHealth, ActiveWormMaxHealth)));
	}

	if (BottomLeftText)
	{
		const FString AmmoStr = BoundGameMode.IsValid() && BoundGameMode->GetAmmoCount(Worm) >= 0
			? FString::Printf(TEXT("[%d]"), BoundGameMode->GetAmmoCount(Worm))
			: TEXT("[INF]");
		BottomLeftText->SetText(FText::FromString(FString::Printf(TEXT("%s %s"), *EquippedWeaponName.ToString(), *AmmoStr)));
	}

	if (BottomCenterBar)
	{
		BottomCenterBar->SetPercent(CurrentChargePower);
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

		// P5.6: Center-Banner sichtbar machen.
		if (CenterBannerText)
		{
			const FString WinnerStr = WinningTeamIndex >= 0
				? FString::Printf(TEXT("Team %d gewinnt!"), WinningTeamIndex)
				: TEXT("Unentschieden!");
			CenterBannerText->SetText(FText::FromString(WinnerStr));
			CenterBannerText->SetVisibility(ESlateVisibility::Visible);
		}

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

void UWormHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		// P5.6: Programmatisches UMG-Layout bauen (C++-Fallback ohne Blueprint).
		CanvasRoot = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		CanvasRoot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = CanvasRoot;

		auto StyleText = [](UTextBlock* TextBlock, int32 FontSize, const FLinearColor& Color)
		{
			TextBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
			TextBlock->SetColorAndOpacity(FSlateColor(Color));
			FSlateFontInfo FontInfo = TextBlock->GetFont();
			FontInfo.Size = FontSize;
			TextBlock->SetFont(FontInfo);
		};

		// Top-Left: Active Worm Name, Team & HP
		TopLeftText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TopLeftText->SetText(FText::FromString(TEXT("Worm | HP: 100/100")));
		StyleText(TopLeftText, 20, FLinearColor::White);
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(TopLeftText))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f));
			CanvasSlot->SetAlignment(FVector2D(0.0f, 0.0f));
			CanvasSlot->SetPosition(FVector2D(24.0f, 20.0f));
			CanvasSlot->SetAutoSize(true);
		}

		// Top-Center: Turn Phase & Countdown
		TopCenterText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TopCenterText->SetText(FText::FromString(TEXT("Aim | 45.0s")));
		StyleText(TopCenterText, 22, FLinearColor(1.0f, 0.92f, 0.2f, 1.0f));
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(TopCenterText))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 0.0f, 0.5f, 0.0f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.0f));
			CanvasSlot->SetPosition(FVector2D(0.0f, 20.0f));
			CanvasSlot->SetAutoSize(true);
		}

		// Top-Right: Wind Direction & Strength
		TopRightText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TopRightText->SetText(FText::FromString(TEXT("Wind: >>> 45%")));
		StyleText(TopRightText, 20, FLinearColor::White);
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(TopRightText))
		{
			CanvasSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
			CanvasSlot->SetAlignment(FVector2D(1.0f, 0.0f));
			CanvasSlot->SetPosition(FVector2D(-24.0f, 20.0f));
			CanvasSlot->SetAutoSize(true);
		}

		// Bottom-Left: Equipped Weapon & Ammo
		BottomLeftText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		BottomLeftText->SetText(FText::FromString(TEXT("Bazooka [INF]")));
		StyleText(BottomLeftText, 20, FLinearColor::White);
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(BottomLeftText))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 1.0f, 0.0f, 1.0f));
			CanvasSlot->SetAlignment(FVector2D(0.0f, 1.0f));
			CanvasSlot->SetPosition(FVector2D(24.0f, -24.0f));
			CanvasSlot->SetAutoSize(true);
		}

		// Bottom-Center: Shot Charge Power (ProgressBar 0.0–1.0)
		BottomCenterBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		BottomCenterBar->SetVisibility(ESlateVisibility::HitTestInvisible);
		BottomCenterBar->SetFillColorAndOpacity(FLinearColor(1.0f, 0.8f, 0.1f, 1.0f));
		BottomCenterBar->SetPercent(0.0f);
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(BottomCenterBar))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
			CanvasSlot->SetPosition(FVector2D(0.0f, -24.0f));
			CanvasSlot->SetSize(FVector2D(240.0f, 22.0f));
		}

		// Center: Match Winner Banner (collapsed until OnMatchEnded)
		CenterBannerText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		CenterBannerText->SetText(FText::FromString(TEXT("Match Over!")));
		StyleText(CenterBannerText, 32, FLinearColor(1.0f, 0.92f, 0.2f, 1.0f));
		CenterBannerText->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* CanvasSlot = CanvasRoot->AddChildToCanvas(CenterBannerText))
		{
			CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CanvasSlot->SetPosition(FVector2D(0.0f, 0.0f));
			CanvasSlot->SetAutoSize(true);
		}

		UE_LOG(LogTemp, Log, TEXT("UWormHUDWidget: C++-UMG-Layout gebaut (Visible, Font>=20, Alignment fix)"));
	}
}

void UWormHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Live-Countdown im Top-Center (wenn GameMode gebunden).
	if (BoundGameMode.IsValid() && TopCenterText)
	{
		const FGameplayTag Phase = BoundGameMode->GetCurrentPhaseTag();
		const FString PhaseName = Phase.ToString().Replace(TEXT("Worms.Turn."), TEXT(""));
		const float TimeLeft = BoundGameMode->GetTurnTimeRemaining();
		TopCenterText->SetText(FText::FromString(FString::Printf(TEXT("%s | %.1fs"), *PhaseName, TimeLeft)));
	}
}