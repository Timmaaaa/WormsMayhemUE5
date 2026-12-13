#include "UI/WormMainMenuWidget.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CheckBox.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Turn/WormSchemeAsset.h"
#include "Settings/WormSettingsSubsystem.h"

UWormMainMenuWidget::UWormMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UWormMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// C++-Fallback: Panel-System mit WidgetSwitcher bauen wenn kein Blueprint.
	if (WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		// Root: WidgetSwitcher für Panel-Navigation
		UWidgetSwitcher* Switcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
		WidgetTree->RootWidget = Switcher;
		PanelSwitcher = Switcher;

		// Panel 0: Hauptmenü
		UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(MainVBox);
		MainMenuPanel = MainVBox;

		// Titel
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Title->SetText(FText::FromString(TEXT("WORMS MAYHEM")));
		Title->SetFontSize(48.0f);
		MainVBox->AddChildToVerticalBox(Title);

		auto MakeButton = [&](UVerticalBox* Parent, const FString& Label) -> UButton*
		{
			UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			UTextBlock* BtnText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BtnText->SetText(FText::FromString(Label));
			BtnText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			Btn->AddChild(BtnText);
			Parent->AddChildToVerticalBox(Btn);
			return Btn;
		};

		CppBtnSkirmish = MakeButton(MainVBox, TEXT("Schnelles Gefecht (Skirmish)"));
		CppBtnSkirmish->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleSkirmishClicked);

		CppBtnOpenWorld = MakeButton(MainVBox, TEXT("OpenWorld-Kampagne"));
		CppBtnOpenWorld->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleOpenWorldClicked);

		CppBtnArmory = MakeButton(MainVBox, TEXT("Armory & Progression"));
		CppBtnArmory->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleArmoryClicked);

		CppBtnMapCreator = MakeButton(MainVBox, TEXT("Map-Creator"));
		CppBtnMapCreator->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleMapCreatorClicked);

		CppBtnModManager = MakeButton(MainVBox, TEXT("Mod-Manager"));
		CppBtnModManager->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleModManagerClicked);

		CppBtnSettings = MakeButton(MainVBox, TEXT("Einstellungen"));
		CppBtnSettings->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleSettingsClicked);

		CppBtnQuit = MakeButton(MainVBox, TEXT("Beenden"));
		CppBtnQuit->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleQuitClicked);

		// Panel 1: Skirmish
		UVerticalBox* SkirmishVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(SkirmishVBox);
		SkirmishPanel = SkirmishVBox;

		CppTxtTeamCount = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		CppTxtTeamCount->SetText(FText::FromString(TEXT("Teams: 2")));
		SkirmishVBox->AddChildToVerticalBox(CppTxtTeamCount);

		CppTxtWormsPerTeam = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		CppTxtWormsPerTeam->SetText(FText::FromString(TEXT("Worms pro Team: 3")));
		SkirmishVBox->AddChildToVerticalBox(CppTxtWormsPerTeam);

		CppChkRealtimeMode = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UTextBlock* ChkLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		ChkLabel->SetText(FText::FromString(TEXT("Echtzeit-Modus")));
		CppChkRealtimeMode->AddChild(ChkLabel);
		CppChkRealtimeMode->OnCheckStateChanged.AddDynamic(this, &UWormMainMenuWidget::HandleRealtimeToggleChanged);
		SkirmishVBox->AddChildToVerticalBox(CppChkRealtimeMode);

		CppBtnStartMatch = MakeButton(SkirmishVBox, TEXT("Match starten"));
		CppBtnStartMatch->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleStartMatchClicked);

		UButton* SkirmishBack = MakeButton(SkirmishVBox, TEXT("Zurück"));
		BackButtons.Add(SkirmishBack);
		SkirmishBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		// Panel 2: OpenWorld (Standalone für Test)
		UVerticalBox* OpenWorldVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(OpenWorldVBox);
		OpenWorldPanel = OpenWorldVBox;

		MakeButton(OpenWorldVBox, TEXT("Neues Abenteuer starten"));
		MakeButton(OpenWorldVBox, TEXT("Spielstand laden"));

		UButton* OpenWorldBack = MakeButton(OpenWorldVBox, TEXT("Zurück"));
		BackButtons.Add(OpenWorldBack);
		OpenWorldBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		// Panel 3: Armory (Standalone für Test)
		UVerticalBox* ArmoryVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(ArmoryVBox);
		ArmoryPanel = ArmoryVBox;

		MakeButton(ArmoryVBox, TEXT("Squad-Perks"));
		MakeButton(ArmoryVBox, TEXT("Cosmetics"));

		UButton* ArmoryBack = MakeButton(ArmoryVBox, TEXT("Zurück"));
		BackButtons.Add(ArmoryBack);
		ArmoryBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		// Panel 4: Map-Creator (Standalone für Test)
		UVerticalBox* MapCreatorVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(MapCreatorVBox);
		MapCreatorPanel = MapCreatorVBox;

		MakeButton(MapCreatorVBox, TEXT("Neue Karte erstellen"));
		MakeButton(MapCreatorVBox, TEXT("Karte laden"));

		UButton* MapCreatorBack = MakeButton(MapCreatorVBox, TEXT("Zurück"));
		BackButtons.Add(MapCreatorBack);
		MapCreatorBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		// Panel 5: Mod-Manager (Standalone für Test)
		UVerticalBox* ModManagerVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(ModManagerVBox);
		ModManagerPanel = ModManagerVBox;

		MakeButton(ModManagerVBox, TEXT("Mods aktivieren/deaktivieren"));

		UButton* ModManagerBack = MakeButton(ModManagerVBox, TEXT("Zurück"));
		BackButtons.Add(ModManagerBack);
		ModManagerBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		// Panel 6: Settings (Standalone für Test)
		UVerticalBox* SettingsVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(SettingsVBox);
		SettingsPanel = SettingsVBox;

		MakeButton(SettingsVBox, TEXT("Grafik"));
		MakeButton(SettingsVBox, TEXT("Audio"));
		MakeButton(SettingsVBox, TEXT("Steuerung"));

		UButton* SettingsBack = MakeButton(SettingsVBox, TEXT("Zurück"));
		BackButtons.Add(SettingsBack);
		SettingsBack->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);

		UE_LOG(LogTemp, Log, TEXT("MainMenu: C++-Layout gebaut (WidgetSwitcher, 7 Panels)"));
	}
}

void UWormMainMenuWidget::HandleButtonClicked()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: Button geklickt"));
}

void UWormMainMenuWidget::HandleSkirmishClicked() { OpenSkirmishMenu(); }
void UWormMainMenuWidget::HandleOpenWorldClicked() { OpenOpenWorldCampaign(); }
void UWormMainMenuWidget::HandleArmoryClicked() { OpenArmoryAndProgression(); }
void UWormMainMenuWidget::HandleMapCreatorClicked() { OpenMapCreator(); }
void UWormMainMenuWidget::HandleModManagerClicked() { OpenModManager(); }
void UWormMainMenuWidget::HandleSettingsClicked() { OpenSettingsAndBugReport(); }
void UWormMainMenuWidget::HandleQuitClicked() { QuitGame(); }

void UWormMainMenuWidget::HandleStartMatchClicked()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: Match starten mit TeamCount=%d, WormsPerTeam=%d, Realtime=%d, 2D=%d"),
		SelectedTeamCount, SelectedWormsPerTeam, bRealtimeMode ? 1 : 0, b2DMode ? 1 : 0);

	// Skirmish-Parameter speichern (für AWormGameMode::InitGame)
	if (UGameInstance* GI = GetGameInstance())
	{
		// Parameter in GameInstance speichern (Future: GameMode liest sie in InitGame)
		// Für jetzt: direkt ins Match mit Standard-Map
	}

	// Ins Match wechseln
	RemoveFromParent();

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}

	// Level starten (für jetzt: TestIsland)
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/TestIsland"));
}

void UWormMainMenuWidget::HandleRealtimeToggleChanged(bool bChecked)
{
	bRealtimeMode = bChecked;

	if (bChecked)
	{
		// Echtzeit-Modus: WormsPerTeam fix auf 1
		SelectedWormsPerTeam = 1;
		if (CppTxtWormsPerTeam)
		{
			CppTxtWormsPerTeam->SetText(FText::FromString(TEXT("Worms pro Team: 1 (gesperrt)")));
		}
	}
	else
	{
		if (CppTxtWormsPerTeam)
		{
			CppTxtWormsPerTeam->SetText(FText::FromString(FString::Printf(TEXT("Worms pro Team: %d"), SelectedWormsPerTeam)));
		}
	}
}

void UWormMainMenuWidget::OpenSkirmishMenu_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenSkirmishMenu -> Panel 1"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(1);
	}
}

void UWormMainMenuWidget::OpenOpenWorldCampaign_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenOpenWorldCampaign -> Panel 2"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(2);
	}
}

void UWormMainMenuWidget::OpenArmoryAndProgression_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenArmoryAndProgression -> Panel 3"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(3);
	}
}

void UWormMainMenuWidget::OpenMapCreator_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenMapCreator -> Panel 4"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(4);
	}
}

void UWormMainMenuWidget::OpenModManager_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenModManager -> Panel 5"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(5);
	}
}

void UWormMainMenuWidget::OpenSettingsAndBugReport_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenSettingsAndBugReport -> Panel 6"));
	if (PanelSwitcher)
	{
		PanelSwitcher->SetActiveWidgetIndex(6);
	}
}

void UWormMainMenuWidget::QuitGame_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: QuitGame aufgerufen"));
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}