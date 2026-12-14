#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameMode/WormGameMode.h"
#include "WormMainMenuWidget.generated.h"

class UButton;
class UWidgetSwitcher;
class UVerticalBox;
class UTextBlock;
class UEditableTextBox;
class UCheckBox;
class UComboBoxString;
class USlider;

/**
 * P1.2: Hauptmenü-Widget.
 *
 * Navigation zu Skirmish, OpenWorld, Armory, Map-Creator, Mod-Manager, Settings & Bug-Report.
 * Delegate-basiert, keine harte GameMode-Abhängigkeit.
 */
UCLASS(Blueprintable, HideCategories = "Input")
class WORMSCORE_API UWormMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UWormMainMenuWidget(const FObjectInitializer& ObjectInitializer);

	// --- Hauptmenü-Navigation (Blueprint-implementiert) ---

	/** Schnelles Gefecht (Skirmish): Team-Anzahl, Würmer pro Team, Level, Scheme. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenSkirmishMenu();
	virtual void OpenSkirmishMenu_Implementation();

	/** OpenWorld-Kampagne: Spielstand laden / neues Abenteuer. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenOpenWorldCampaign();
	virtual void OpenOpenWorldCampaign_Implementation();

	/** Armory & Progression: Squad-Perks, Hats, Grabsteine, Voicebanks, Waffen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenArmoryAndProgression();
	virtual void OpenArmoryAndProgression_Implementation();

	/** Map-Creator: Editor starten oder .wmap laden. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenMapCreator();
	virtual void OpenMapCreator_Implementation();

	/** Mod-Manager: Mods aktivieren/deaktivieren, LoadOrder einsehen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenModManager();
	virtual void OpenModManager_Implementation();

	/** Einstellungen & Bug-Report. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenSettingsAndBugReport();
	virtual void OpenSettingsAndBugReport_Implementation();

	/** Spiel beenden. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void QuitGame();
	virtual void QuitGame_Implementation();

	/** Baut das HUD programmatisch auf (C++-Fallback ohne Blueprint). */
	virtual void NativeOnInitialized() override;

	// --- P1.2: Test-Zugriff (public für Automation-Tests) ---

	/** Callback für Echtzeit-Toggle (public für Test). */
	void SetRealtimeToggle(bool bChecked) { HandleRealtimeToggleChanged(bChecked); }

	// --- P1.2: Skirmish-Parameter (Match starten) ---

	/** Skirmish-Parameter (Team-Anzahl, Würmer pro Team, Level, Scheme). */
	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	int32 SelectedTeamCount = 2;

	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	int32 SelectedWormsPerTeam = 3;

	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	FString SelectedLevelMap;

	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	TObjectPtr<UWormSchemeAsset> SelectedScheme;

	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	bool bRealtimeMode = false;

	UPROPERTY(BlueprintReadWrite, Category = "MainMenu|Skirmish")
	bool b2DMode = false;

	// --- P1.2: Panel-State ---

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UWidgetSwitcher> PanelSwitcher;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> MainMenuPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> SkirmishPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> OpenWorldPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> ArmoryPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> MapCreatorPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> ModManagerPanel;

	UPROPERTY(BlueprintReadOnly, Category = "MainMenu|State")
	TObjectPtr<UVerticalBox> SettingsPanel;

	// --- P1.2: Skirmish-Panel Widgets (public für Test) ---
	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> CppBtnStartMatch;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TArray<TObjectPtr<UButton>> BackButtons;

	// --- P1.1: Skirmish-Panel Edit-Widgets (public für Test) ---
	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UEditableTextBox> CppEditTeamCount;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UEditableTextBox> CppEditWormsPerTeam;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UCheckBox> CppChk2DMode;

	// --- P1.5: Level- & Scheme-Dropdown (public für Test) ---
	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UComboBoxString> CppCmbLevelMap;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UComboBoxString> CppCmbScheme;

	// --- P1.2: Settings-Panel Widgets (public für Test) ---
	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UComboBoxString> CppCmbGraphicsPreset;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<USlider> CppSldMasterVolume;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<USlider> CppSldSfxVolume;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<USlider> CppSldMusicVolume;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<USlider> CppSldVoicebankVolume;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<USlider> CppSldSensitivity;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "MainMenu|Widgets")
	TObjectPtr<UCheckBox> CppChkInvertY;

private:
	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleSkirmishClicked();

	UFUNCTION()
	void HandleOpenWorldClicked();

	UFUNCTION()
	void HandleArmoryClicked();

	UFUNCTION()
	void HandleMapCreatorClicked();

	UFUNCTION()
	void HandleModManagerClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleStartMatchClicked();

	UFUNCTION()
	void HandleRealtimeToggleChanged(bool bChecked);

	UFUNCTION()
	void Handle2DToggleChanged(bool bChecked);

	UFUNCTION()
	void HandleTeamCountCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleWormsPerTeamCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	// --- P1.2: Settings-Panel Handler ---

	UFUNCTION()
	void HandleGraphicsPresetChanged(FString SelectedItem, ESelectInfo::Type SelectInfo);

	UFUNCTION()
	void HandleMasterVolumeChanged(float Value);

	UFUNCTION()
	void HandleSfxVolumeChanged(float Value);

	UFUNCTION()
	void HandleMusicVolumeChanged(float Value);

	UFUNCTION()
	void HandleVoicebankVolumeChanged(float Value);

	UFUNCTION()
	void HandleSensitivityChanged(float Value);

	UFUNCTION()
	void HandleInvertYChanged(bool bChecked);

	// --- P1.5: Level/Scheme Handler ---

	UFUNCTION()
	void HandleLevelMapChanged(FString SelectedItem, ESelectInfo::Type SelectInfo);

	UFUNCTION()
	void HandleSchemeChanged(FString SelectedItem, ESelectInfo::Type SelectInfo);

	void PopulateLevelMapDropdown();
	void PopulateSchemeDropdown();

protected:
	// --- BP-Widgets (optional, via BindWidget) ---

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnSkirmish;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnOpenWorld;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnArmory;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnMapCreator;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnModManager;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnSettings;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnQuit;

	// --- C++-Layout-Widgets (via NativeOnInitialized) ---
	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnSkirmish;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnOpenWorld;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnArmory;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnMapCreator;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnModManager;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnSettings;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnQuit;

	// --- P1.2: Skirmish-Panel Widgets ---
	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnSkirmishBack;

	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> CppChkRealtimeMode;
};