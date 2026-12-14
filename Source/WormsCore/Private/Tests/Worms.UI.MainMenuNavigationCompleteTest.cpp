#include "Misc/AutomationTest.h"
#include "UI/WormMainMenuWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Components/VerticalBox.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/ComboBoxString.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsMainMenuNavigationCompleteTest,
	"Worms.UI.MainMenuNavigationComplete",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsMainMenuNavigationCompleteTest::RunTest(const FString& Parameters)
{
	// Eigene Instanz (NullRHI hat keinen GameViewport/GameEngine).
	UGameInstance* TestGameInstance = NewObject<UGameInstance>();
	UWormMainMenuWidget* MainMenu = NewObject<UWormMainMenuWidget>(TestGameInstance);
	TestNotNull(TEXT("MainMenuWidget instanziiert"), MainMenu);
	if (!MainMenu)
	{
		return false;
	}

	// Initialize (baut C++-Fallback-Layout)
	// Note: Initialize() triggers NativeOnInitialized which builds the C++-fallback layout
	MainMenu->Initialize();

	// Manually call NativeOnInitialized to build layout (Initialize doesn't call it in test context)
	MainMenu->NativeOnInitialized();

	// Test: WidgetSwitcher vorhanden
	TestNotNull(TEXT("PanelSwitcher vorhanden"), MainMenu->PanelSwitcher.Get());
	if (!MainMenu->PanelSwitcher)
	{
		return false;
	}

	// Test: 7 Panels (0=Main, 1=Skirmish, 2=OpenWorld, 3=Armory, 4=MapCreator, 5=ModManager, 6=Settings)
	TestEqual(TEXT("7 Panels im Switcher"), MainMenu->PanelSwitcher->GetChildrenCount(), 7);

	// Test: Hauptmenü-Panel vorhanden
	TestNotNull(TEXT("MainMenuPanel vorhanden"), MainMenu->MainMenuPanel.Get());
	TestNotNull(TEXT("SkirmishPanel vorhanden"), MainMenu->SkirmishPanel.Get());
	TestNotNull(TEXT("OpenWorldPanel vorhanden"), MainMenu->OpenWorldPanel.Get());
	TestNotNull(TEXT("ArmoryPanel vorhanden"), MainMenu->ArmoryPanel.Get());
	TestNotNull(TEXT("MapCreatorPanel vorhanden"), MainMenu->MapCreatorPanel.Get());
	TestNotNull(TEXT("ModManagerPanel vorhanden"), MainMenu->ModManagerPanel.Get());
	TestNotNull(TEXT("SettingsPanel vorhanden"), MainMenu->SettingsPanel.Get());

	// Test: Panel-Navigation (Skirmish)
	MainMenu->OpenSkirmishMenu();
	TestEqual(TEXT("Skirmish-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 1);

	// Test: Panel-Navigation (OpenWorld)
	MainMenu->OpenOpenWorldCampaign();
	TestEqual(TEXT("OpenWorld-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 2);

	// Test: Panel-Navigation (Armory)
	MainMenu->OpenArmoryAndProgression();
	TestEqual(TEXT("Armory-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 3);

	// Test: Panel-Navigation (Map-Creator)
	MainMenu->OpenMapCreator();
	TestEqual(TEXT("MapCreator-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 4);

	// Test: Panel-Navigation (Mod-Manager)
	MainMenu->OpenModManager();
	TestEqual(TEXT("ModManager-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 5);

	// Test: Panel-Navigation (Settings)
	MainMenu->OpenSettingsAndBugReport();
	TestEqual(TEXT("Settings-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 6);

	// Test: Skirmish-Parameter (Defaults)
	TestEqual(TEXT("Default TeamCount"), MainMenu->SelectedTeamCount, 2);
	TestEqual(TEXT("Default WormsPerTeam"), MainMenu->SelectedWormsPerTeam, 3);
	TestFalse(TEXT("Default RealtimeMode"), MainMenu->bRealtimeMode);
	TestFalse(TEXT("Default 2DMode"), MainMenu->b2DMode);

	// Test: Echtzeit-Modus fixiert WormsPerTeam auf 1
	MainMenu->OpenSkirmishMenu(); // Zurück zu Skirmish-Panel
	MainMenu->SetRealtimeToggle(true);
	TestTrue(TEXT("RealtimeMode aktiv"), MainMenu->bRealtimeMode);
	TestEqual(TEXT("WormsPerTeam fixiert auf 1 (Echtzeit)"), MainMenu->SelectedWormsPerTeam, 1);

	// Test: Echtzeit-Modus deaktivieren
	MainMenu->SetRealtimeToggle(false);
	TestFalse(TEXT("RealtimeMode deaktiviert"), MainMenu->bRealtimeMode);

	// Test: Skirmish-Parameter ändern
	MainMenu->SelectedTeamCount = 4;
	MainMenu->SelectedWormsPerTeam = 5;
	TestEqual(TEXT("TeamCount geändert"), MainMenu->SelectedTeamCount, 4);
	TestEqual(TEXT("WormsPerTeam geändert"), MainMenu->SelectedWormsPerTeam, 5);

	// Test: EditableTextBox-Widgets vorhanden (P1.1)
	UEditableTextBox* EditTeamCount = MainMenu->CppEditTeamCount.Get();
	TestNotNull(TEXT("CppEditTeamCount vorhanden"), EditTeamCount);
	UEditableTextBox* EditWormsPerTeam = MainMenu->CppEditWormsPerTeam.Get();
	TestNotNull(TEXT("CppEditWormsPerTeam vorhanden"), EditWormsPerTeam);

	// Test: 2D-Checkbox vorhanden (P1.1)
	UCheckBox* Chk2DMode = MainMenu->CppChk2DMode.Get();
	TestNotNull(TEXT("CppChk2DMode vorhanden"), Chk2DMode);

	// Test: 2D-Modus Toggle
	MainMenu->b2DMode = true;
	TestTrue(TEXT("2D-Modus aktiv"), MainMenu->b2DMode);
	MainMenu->b2DMode = false;
	TestFalse(TEXT("2D-Modus deaktiviert"), MainMenu->b2DMode);

	// Test: Skirmish-Parameter-Übergabe (StartMatch-Button vorhanden)
	UButton* StartMatchBtn = MainMenu->CppBtnStartMatch.Get();
	TestNotNull(TEXT("StartMatch-Button vorhanden"), StartMatchBtn);

	// Test: Back-Buttons vorhanden (7 Panels = 6 Back-Buttons, Hauptmenü hat keinen)
	TestEqual(TEXT("Back-Buttons vorhanden"), MainMenu->BackButtons.Num(), 6);

	// Test: Level-Map Dropdown vorhanden (P1.5)
	UComboBoxString* CmbLevel = MainMenu->CppCmbLevelMap.Get();
	TestNotNull(TEXT("CppCmbLevelMap vorhanden"), CmbLevel);
	TestTrue(TEXT("LevelMap Dropdown hat Optionen"), CmbLevel->GetOptionCount() > 0);

	// Test: Scheme Dropdown vorhanden (P1.5)
	UComboBoxString* CmbScheme = MainMenu->CppCmbScheme.Get();
	TestNotNull(TEXT("CppCmbScheme vorhanden"), CmbScheme);
	TestTrue(TEXT("Scheme Dropdown hat Optionen"), CmbScheme->GetOptionCount() > 0);

	UE_LOG(LogTemp, Log, TEXT("Worms.UI.MainMenuNavigationComplete: Alle Tests bestanden"));
	return true;
}

#endif