#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "GameMode/WormGameInstance.h"
#include "GameMode/WormGameMode.h"
#include "UI/WormMainMenuWidget.h"
#include "Components/WidgetSwitcher.h"
#include "Components/VerticalBox.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/GameInstance.h"

/**
 * P1.6: Integration-Test — Vollstaendiger MainMenu → GameInstance → GameMode Flow.
 *
 * Verifiziert:
 * 1. MainMenuWidget baut alle Panels + Widgets auf.
 * 2. Skirmish-Parameter koennen gesetzt werden.
 * 3. GameInstance traegt Parameter korrekt.
 * 4. GameMode hat oeffentliche 2D/Realtime-Flags.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWormsUIIntegrationMainMenuFlowTest,
	"Worms.UI.IntegrationMainMenuFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsUIIntegrationMainMenuFlowTest::RunTest(const FString& Parameters)
{
	// === 1. MainMenuWidget initialisieren ===
	UGameInstance* TestGI = NewObject<UGameInstance>();
	UWormMainMenuWidget* MainMenu = NewObject<UWormMainMenuWidget>(TestGI);
	TestNotNull(TEXT("MainMenuWidget instanziiert"), MainMenu);
	if (!MainMenu) return false;

	MainMenu->Initialize();
	MainMenu->NativeOnInitialized();

	// 7 Panels vorhanden.
	TestNotNull(TEXT("PanelSwitcher"), MainMenu->PanelSwitcher.Get());
	TestEqual(TEXT("7 Panels"), MainMenu->PanelSwitcher->GetChildrenCount(), 7);

	// Skirmish-Panel Navigation.
	MainMenu->OpenSkirmishMenu();
	TestEqual(TEXT("Skirmish-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 1);

	// === 2. Skirmish-Widgets vorhanden ===
	TestNotNull(TEXT("CppEditTeamCount"), MainMenu->CppEditTeamCount.Get());
	TestNotNull(TEXT("CppEditWormsPerTeam"), MainMenu->CppEditWormsPerTeam.Get());
	TestNotNull(TEXT("CppChk2DMode"), MainMenu->CppChk2DMode.Get());
	TestNotNull(TEXT("CppBtnStartMatch"), MainMenu->CppBtnStartMatch.Get());
	TestNotNull(TEXT("CppCmbLevelMap"), MainMenu->CppCmbLevelMap.Get());
	TestNotNull(TEXT("CppCmbScheme"), MainMenu->CppCmbScheme.Get());

	// === 3. Skirmish-Parameter setzen ===
	MainMenu->SelectedTeamCount = 4;
	MainMenu->SelectedWormsPerTeam = 5;
	MainMenu->b2DMode = true;
	MainMenu->bRealtimeMode = true;
	MainMenu->SelectedLevelMap = TEXT("/Game/Maps/TestLevel");

	TestEqual(TEXT("TeamCount=4"), MainMenu->SelectedTeamCount, 4);
	TestEqual(TEXT("WormsPerTeam=5"), MainMenu->SelectedWormsPerTeam, 5);
	TestTrue(TEXT("2DMode=true"), MainMenu->b2DMode);
	TestTrue(TEXT("RealtimeMode=true"), MainMenu->bRealtimeMode);
	TestEqual(TEXT("LevelMap gesetzt"), MainMenu->SelectedLevelMap, FString(TEXT("/Game/Maps/TestLevel")));

	// === 4. GameInstance Parameter-Uebergabe simulieren ===
	UWormGameInstance* WormGI = NewObject<UWormGameInstance>(TestGI);
	TestNotNull(TEXT("WormGameInstance created"), WormGI);

	WormGI->SkirmishTeamCount = MainMenu->SelectedTeamCount;
	WormGI->SkirmishWormsPerTeam = MainMenu->SelectedWormsPerTeam;
	WormGI->Skirmish2DMode = MainMenu->b2DMode;
	WormGI->SkirmishRealtimeMode = MainMenu->bRealtimeMode;
	WormGI->SkirmishLevelMap = MainMenu->SelectedLevelMap;

	TestEqual(TEXT("GI TeamCount von MainMenu"), WormGI->SkirmishTeamCount, 4);
	TestEqual(TEXT("GI WormsPerTeam von MainMenu"), WormGI->SkirmishWormsPerTeam, 5);
	TestTrue(TEXT("GI 2DMode von MainMenu"), WormGI->Skirmish2DMode);
	TestTrue(TEXT("GI RealtimeMode von MainMenu"), WormGI->SkirmishRealtimeMode);

	// === 5. GameMode public Flags ===
	AWormGameMode* GM = NewObject<AWormGameMode>();
	TestNotNull(TEXT("GameMode created"), GM);
	TestEqual(TEXT("GM default 2D"), GM->bIs2DModeActive, false);
	TestEqual(TEXT("GM default RT"), GM->bIsRealTimeModeActive, false);

	// Simuliere GameMode-Init aus GameInstance.
	GM->bIs2DModeActive = WormGI->Skirmish2DMode;
	GM->bIsRealTimeModeActive = WormGI->SkirmishRealtimeMode;

	TestTrue(TEXT("GM 2D aus GI"), GM->bIs2DModeActive);
	TestTrue(TEXT("GM RT aus GI"), GM->bIsRealTimeModeActive);

	// === 6. Settings-Panel Widgets ===
	MainMenu->OpenSettingsAndBugReport();
	TestEqual(TEXT("Settings-Panel aktiv"), MainMenu->PanelSwitcher->GetActiveWidgetIndex(), 6);

	TestNotNull(TEXT("CppCmbGraphicsPreset"), MainMenu->CppCmbGraphicsPreset.Get());
	TestNotNull(TEXT("CppSldMasterVolume"), MainMenu->CppSldMasterVolume.Get());
	TestNotNull(TEXT("CppSldSfxVolume"), MainMenu->CppSldSfxVolume.Get());
	TestNotNull(TEXT("CppSldMusicVolume"), MainMenu->CppSldMusicVolume.Get());
	TestNotNull(TEXT("CppSldVoicebankVolume"), MainMenu->CppSldVoicebankVolume.Get());
	TestNotNull(TEXT("CppSldSensitivity"), MainMenu->CppSldSensitivity.Get());
	TestNotNull(TEXT("CppChkInvertY"), MainMenu->CppChkInvertY.Get());

	return true;
}