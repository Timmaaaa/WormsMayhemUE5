#include "UI/WormMainMenuWidget.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Turn/WormSchemeAsset.h"
#include "Settings/WormSettingsSubsystem.h"
#include "GameMode/WormGameInstance.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"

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

		// Team Count (EditableTextBox)
		UTextBlock* TxtTeamLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtTeamLabel->SetText(FText::FromString(TEXT("Anzahl Teams:")));
		SkirmishVBox->AddChildToVerticalBox(TxtTeamLabel);

		CppEditTeamCount = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
		CppEditTeamCount->SetText(FText::FromString(FString::FromInt(SelectedTeamCount)));
		CppEditTeamCount->OnTextCommitted.AddDynamic(this, &UWormMainMenuWidget::HandleTeamCountCommitted);
		SkirmishVBox->AddChildToVerticalBox(CppEditTeamCount);

		// Worms per Team (EditableTextBox)
		UTextBlock* TxtWormsLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtWormsLabel->SetText(FText::FromString(TEXT("Würmer pro Team:")));
		SkirmishVBox->AddChildToVerticalBox(TxtWormsLabel);

		CppEditWormsPerTeam = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
		CppEditWormsPerTeam->SetText(FText::FromString(FString::FromInt(SelectedWormsPerTeam)));
		CppEditWormsPerTeam->OnTextCommitted.AddDynamic(this, &UWormMainMenuWidget::HandleWormsPerTeamCommitted);
		SkirmishVBox->AddChildToVerticalBox(CppEditWormsPerTeam);

		// 2D-Modus Checkbox
		CppChk2DMode = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UTextBlock* Chk2DLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Chk2DLabel->SetText(FText::FromString(TEXT("2D-Modus (Seitenansicht)")));
		CppChk2DMode->AddChild(Chk2DLabel);
		CppChk2DMode->OnCheckStateChanged.AddDynamic(this, &UWormMainMenuWidget::Handle2DToggleChanged);
		SkirmishVBox->AddChildToVerticalBox(CppChk2DMode);

		// Echtzeit-Modus Checkbox
		CppChkRealtimeMode = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UTextBlock* ChkLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		ChkLabel->SetText(FText::FromString(TEXT("Echtzeit-Modus")));
		CppChkRealtimeMode->AddChild(ChkLabel);
		CppChkRealtimeMode->OnCheckStateChanged.AddDynamic(this, &UWormMainMenuWidget::HandleRealtimeToggleChanged);
		SkirmishVBox->AddChildToVerticalBox(CppChkRealtimeMode);

		// Level Map Dropdown (P1.5)
		UTextBlock* TxtLevelLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtLevelLabel->SetText(FText::FromString(TEXT("Level / Karte:")));
		SkirmishVBox->AddChildToVerticalBox(TxtLevelLabel);

		CppCmbLevelMap = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		PopulateLevelMapDropdown();
		CppCmbLevelMap->OnSelectionChanged.AddDynamic(this, &UWormMainMenuWidget::HandleLevelMapChanged);
		SkirmishVBox->AddChildToVerticalBox(CppCmbLevelMap);

		// Scheme Dropdown (P1.5)
		UTextBlock* TxtSchemeLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtSchemeLabel->SetText(FText::FromString(TEXT("Spiel-Scheme:")));
		SkirmishVBox->AddChildToVerticalBox(TxtSchemeLabel);

		CppCmbScheme = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		PopulateSchemeDropdown();
		CppCmbScheme->OnSelectionChanged.AddDynamic(this, &UWormMainMenuWidget::HandleSchemeChanged);
		SkirmishVBox->AddChildToVerticalBox(CppCmbScheme);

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

		// Panel 6: Settings (P1.2: Funktionsfähige Controls)
		UVerticalBox* SettingsVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Switcher->AddChild(SettingsVBox);
		SettingsPanel = SettingsVBox;

		// Graphics-Preset ComboBox
		UTextBlock* TxtGraphicsLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtGraphicsLabel->SetText(FText::FromString(TEXT("Grafik-Preset:")));
		SettingsVBox->AddChildToVerticalBox(TxtGraphicsLabel);

		CppCmbGraphicsPreset = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
		CppCmbGraphicsPreset->AddOption(TEXT("Low"));
		CppCmbGraphicsPreset->AddOption(TEXT("Medium"));
		CppCmbGraphicsPreset->AddOption(TEXT("High"));
		CppCmbGraphicsPreset->AddOption(TEXT("8GB VRAM Safe"));
		CppCmbGraphicsPreset->SetSelectedIndex(1);
		CppCmbGraphicsPreset->OnSelectionChanged.AddDynamic(this, &UWormMainMenuWidget::HandleGraphicsPresetChanged);
		SettingsVBox->AddChildToVerticalBox(CppCmbGraphicsPreset);

		// Audio-Mixer
		UTextBlock* TxtAudioLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtAudioLabel->SetText(FText::FromString(TEXT("Audio:")));
		SettingsVBox->AddChildToVerticalBox(TxtAudioLabel);

		// Master Volume
		UTextBlock* TxtMasterLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtMasterLabel->SetText(FText::FromString(TEXT("Master:")));
		SettingsVBox->AddChildToVerticalBox(TxtMasterLabel);

		CppSldMasterVolume = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
		CppSldMasterVolume->SetMinValue(0.0f);
		CppSldMasterVolume->SetMaxValue(1.0f);
		CppSldMasterVolume->SetValue(1.0f);
		CppSldMasterVolume->OnValueChanged.AddDynamic(this, &UWormMainMenuWidget::HandleMasterVolumeChanged);
		SettingsVBox->AddChildToVerticalBox(CppSldMasterVolume);

		// SFX Volume
		UTextBlock* TxtSfxLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtSfxLabel->SetText(FText::FromString(TEXT("SFX:")));
		SettingsVBox->AddChildToVerticalBox(TxtSfxLabel);

		CppSldSfxVolume = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
		CppSldSfxVolume->SetMinValue(0.0f);
		CppSldSfxVolume->SetMaxValue(1.0f);
		CppSldSfxVolume->SetValue(1.0f);
		CppSldSfxVolume->OnValueChanged.AddDynamic(this, &UWormMainMenuWidget::HandleSfxVolumeChanged);
		SettingsVBox->AddChildToVerticalBox(CppSldSfxVolume);

		// Music Volume
		UTextBlock* TxtMusicLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtMusicLabel->SetText(FText::FromString(TEXT("Musik:")));
		SettingsVBox->AddChildToVerticalBox(TxtMusicLabel);

		CppSldMusicVolume = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
		CppSldMusicVolume->SetMinValue(0.0f);
		CppSldMusicVolume->SetMaxValue(1.0f);
		CppSldMusicVolume->SetValue(1.0f);
		CppSldMusicVolume->OnValueChanged.AddDynamic(this, &UWormMainMenuWidget::HandleMusicVolumeChanged);
		SettingsVBox->AddChildToVerticalBox(CppSldMusicVolume);

		// Voicebank Volume
		UTextBlock* TxtVoicebankLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtVoicebankLabel->SetText(FText::FromString(TEXT("Voicebank:")));
		SettingsVBox->AddChildToVerticalBox(TxtVoicebankLabel);

		CppSldVoicebankVolume = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
		CppSldVoicebankVolume->SetMinValue(0.0f);
		CppSldVoicebankVolume->SetMaxValue(1.0f);
		CppSldVoicebankVolume->SetValue(1.0f);
		CppSldVoicebankVolume->OnValueChanged.AddDynamic(this, &UWormMainMenuWidget::HandleVoicebankVolumeChanged);
		SettingsVBox->AddChildToVerticalBox(CppSldVoicebankVolume);

		// Gameplay-Einstellungen
		UTextBlock* TxtGameplayLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtGameplayLabel->SetText(FText::FromString(TEXT("Steuerung:")));
		SettingsVBox->AddChildToVerticalBox(TxtGameplayLabel);

		// Sensitivity
		UTextBlock* TxtSensLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TxtSensLabel->SetText(FText::FromString(TEXT("Maus-Empfindlichkeit:")));
		SettingsVBox->AddChildToVerticalBox(TxtSensLabel);

		CppSldSensitivity = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
		CppSldSensitivity->SetMinValue(0.1f);
		CppSldSensitivity->SetMaxValue(5.0f);
		CppSldSensitivity->SetValue(1.0f);
		CppSldSensitivity->OnValueChanged.AddDynamic(this, &UWormMainMenuWidget::HandleSensitivityChanged);
		SettingsVBox->AddChildToVerticalBox(CppSldSensitivity);

		// Invert Y
		CppChkInvertY = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
		UTextBlock* ChkInvertLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		ChkInvertLabel->SetText(FText::FromString(TEXT("Y-Achse invertieren")));
		CppChkInvertY->AddChild(ChkInvertLabel);
		CppChkInvertY->OnCheckStateChanged.AddDynamic(this, &UWormMainMenuWidget::HandleInvertYChanged);
		SettingsVBox->AddChildToVerticalBox(CppChkInvertY);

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

	// Skirmish-Parameter in GameInstance speichern (für AWormGameMode::InitGame)
	if (UWormGameInstance* WormGI = Cast<UWormGameInstance>(GetGameInstance()))
	{
		WormGI->SkirmishTeamCount = SelectedTeamCount;
		WormGI->SkirmishWormsPerTeam = SelectedWormsPerTeam;
		WormGI->SkirmishLevelMap = SelectedLevelMap;
		WormGI->SkirmishScheme = SelectedScheme;
		WormGI->Skirmish2DMode = b2DMode;
		WormGI->SkirmishRealtimeMode = bRealtimeMode;

		UE_LOG(LogTemp, Log, TEXT("MainMenu: Parameter in GameInstance gespeichert"));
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
		if (CppEditWormsPerTeam)
		{
			CppEditWormsPerTeam->SetText(FText::FromString(TEXT("1")));
			CppEditWormsPerTeam->SetIsEnabled(false);
		}
	}
	else
	{
		if (CppEditWormsPerTeam)
		{
			CppEditWormsPerTeam->SetIsEnabled(true);
			CppEditWormsPerTeam->SetText(FText::FromString(FString::FromInt(SelectedWormsPerTeam)));
		}
	}
}

void UWormMainMenuWidget::Handle2DToggleChanged(bool bChecked)
{
	b2DMode = bChecked;
	UE_LOG(LogTemp, Log, TEXT("MainMenu: 2D-Modus %s"), bChecked ? TEXT("aktiviert") : TEXT("deaktiviert"));
}

void UWormMainMenuWidget::HandleTeamCountCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnUserMovedFocus || CommitMethod == ETextCommit::OnEnter)
	{
		int32 NewValue = FCString::Atoi(*Text.ToString());
		NewValue = FMath::Clamp(NewValue, 2, 8);
		SelectedTeamCount = NewValue;
		CppEditTeamCount->SetText(FText::FromString(FString::FromInt(NewValue)));
		UE_LOG(LogTemp, Log, TEXT("MainMenu: TeamCount = %d"), SelectedTeamCount);
	}
}

void UWormMainMenuWidget::HandleWormsPerTeamCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnUserMovedFocus || CommitMethod == ETextCommit::OnEnter)
	{
		int32 NewValue = FCString::Atoi(*Text.ToString());
		NewValue = FMath::Clamp(NewValue, 1, 8);
		SelectedWormsPerTeam = NewValue;
		CppEditWormsPerTeam->SetText(FText::FromString(FString::FromInt(NewValue)));
		UE_LOG(LogTemp, Log, TEXT("MainMenu: WormsPerTeam = %d"), SelectedWormsPerTeam);
	}
}

// --- P1.2: Settings-Panel Handler ---

void UWormMainMenuWidget::HandleGraphicsPresetChanged(FString SelectedItem, ESelectInfo::Type SelectInfo)
{
	int32 SelectedIndex = CppCmbGraphicsPreset->GetSelectedIndex();
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		SettingsSys->ApplyGraphicsPreset(SelectedIndex);
		UE_LOG(LogTemp, Log, TEXT("MainMenu: Grafik-Preset '%s' (Index %d) angewendet"), *SelectedItem, SelectedIndex);
	}
}

void UWormMainMenuWidget::HandleMasterVolumeChanged(float Value)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->MasterVolume = Value;
			SettingsSys->SaveSettings();
			SettingsSys->SetAudioVolumes(Value, Save->SfxVolume, Save->MusicVolume, Save->VoicebankVolume);
		}
	}
}

void UWormMainMenuWidget::HandleSfxVolumeChanged(float Value)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->SfxVolume = Value;
			SettingsSys->SaveSettings();
			SettingsSys->SetAudioVolumes(Save->MasterVolume, Value, Save->MusicVolume, Save->VoicebankVolume);
		}
	}
}

void UWormMainMenuWidget::HandleMusicVolumeChanged(float Value)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->MusicVolume = Value;
			SettingsSys->SaveSettings();
			SettingsSys->SetAudioVolumes(Save->MasterVolume, Save->SfxVolume, Value, Save->VoicebankVolume);
		}
	}
}

void UWormMainMenuWidget::HandleVoicebankVolumeChanged(float Value)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->VoicebankVolume = Value;
			SettingsSys->SaveSettings();
			SettingsSys->SetAudioVolumes(Save->MasterVolume, Save->SfxVolume, Save->MusicVolume, Value);
		}
	}
}

void UWormMainMenuWidget::HandleSensitivityChanged(float Value)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->CameraSensitivity = Value;
			SettingsSys->SaveSettings();
			SettingsSys->SetGameplayInput(Value, Save->bInvertYAxis);
		}
	}
}

void UWormMainMenuWidget::HandleInvertYChanged(bool bChecked)
{
	UWormSettingsSubsystem* SettingsSys = GetGameInstance()->GetSubsystem<UWormSettingsSubsystem>();
	if (SettingsSys)
	{
		UWormSaveGame* Save = SettingsSys->GetSaveGame();
		if (Save)
		{
			Save->bInvertYAxis = bChecked;
			SettingsSys->SaveSettings();
			SettingsSys->SetGameplayInput(Save->CameraSensitivity, bChecked);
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

// --- P1.5: Level- & Scheme-Dropdown ---

void UWormMainMenuWidget::PopulateLevelMapDropdown()
{
	if (!CppCmbLevelMap) return;

	CppCmbLevelMap->ClearOptions();
	CppCmbLevelMap->AddOption(TEXT("Zufall (Zufaellig)"));

	// Scan for Level-Maps under /Game/Maps/
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByPath(FName(TEXT("/Game/Maps")), Assets, /*bSubtree=*/true);

	for (const FAssetData& Asset : Assets)
	{
		if (Asset.AssetClassPath == UWorld::StaticClass()->GetClassPathName())
		{
			FString MapName = Asset.AssetName.ToString();
			if (!MapName.StartsWith(TEXT("MM_")) && !MapName.StartsWith(TEXT("L_")) && !MapName.StartsWith(TEXT("Test")))
			{
				CppCmbLevelMap->AddOption(MapName);
			}
		}
	}

	if (CppCmbLevelMap->GetOptionCount() > 0)
	{
		CppCmbLevelMap->SetSelectedIndex(0);
		SelectedLevelMap = TEXT("Random");
	}
}

void UWormMainMenuWidget::PopulateSchemeDropdown()
{
	if (!CppCmbScheme) return;

	CppCmbScheme->ClearOptions();
	CppCmbScheme->AddOption(TEXT("Standard (Kein Scheme)"));

	// Scan for Scheme-Assets under /Game/Schemes/
	IAssetRegistry& AssetRegistry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	TArray<FAssetData> Assets;
	AssetRegistry.GetAssetsByPath(FName(TEXT("/Game/Schemes")), Assets, /*bSubtree=*/true);

	for (const FAssetData& Asset : Assets)
	{
		if (Asset.AssetClassPath == UWormSchemeAsset::StaticClass()->GetClassPathName())
		{
			CppCmbScheme->AddOption(Asset.AssetName.ToString());
		}
	}

	if (CppCmbScheme->GetOptionCount() > 0)
	{
		CppCmbScheme->SetSelectedIndex(0);
		SelectedScheme = nullptr;
	}
}

void UWormMainMenuWidget::HandleLevelMapChanged(FString SelectedItem, ESelectInfo::Type SelectInfo)
{
	if (SelectedItem == TEXT("Zufall (Zufaellig)"))
	{
		SelectedLevelMap = TEXT("Random");
	}
	else
	{
		SelectedLevelMap = TEXT("/Game/Maps/") + SelectedItem;
	}
	UE_LOG(LogTemp, Log, TEXT("MainMenu: LevelMap gewaehlt — %s"), *SelectedLevelMap);
}

void UWormMainMenuWidget::HandleSchemeChanged(FString SelectedItem, ESelectInfo::Type SelectInfo)
{
	if (SelectedItem == TEXT("Standard (Kein Scheme)"))
	{
		SelectedScheme = nullptr;
	}
	else
	{
		// Resolve asset path from name.
		FString AssetPath = FString::Printf(TEXT("/Game/Schemes/%s.%s"), *SelectedItem, *SelectedItem);
		UWormSchemeAsset* Found = FindObject<UWormSchemeAsset>(nullptr, *AssetPath);
		if (!Found)
		{
			// Try loading.
			Found = LoadObject<UWormSchemeAsset>(nullptr, *AssetPath);
		}
		SelectedScheme = Found;
	}
	UE_LOG(LogTemp, Log, TEXT("MainMenu: Scheme gewaehlt — %s"), SelectedScheme ? *SelectedScheme->GetName() : TEXT("nullptr"));
}