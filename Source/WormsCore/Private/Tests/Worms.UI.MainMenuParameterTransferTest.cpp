#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "GameMode/WormGameInstance.h"
#include "GameMode/WormGameMode.h"

/**
 * P1.4: Verifiziert dass UWormGameInstance Skirmish-Parameter korrekt traegt
 * und AWormGameMode 2D/Realtime-Flags public exponiert fuer MainMenu-Uebergabe.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWormsUIMainMenuParameterTransferTest,
	"Worms.UI.MainMenuParameterTransfer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsUIMainMenuParameterTransferTest::RunTest(const FString& Parameters)
{
	// 1. GameInstance-Defaults korrekt.
	UWormGameInstance* WormGI = NewObject<UWormGameInstance>();
	TestNotNull(TEXT("WormGameInstance created"), WormGI);
	TestEqual(TEXT("Default SkirmishTeamCount"), WormGI->SkirmishTeamCount, 2);
	TestEqual(TEXT("Default SkirmishWormsPerTeam"), WormGI->SkirmishWormsPerTeam, 3);
	TestEqual(TEXT("Default Skirmish2DMode"), WormGI->Skirmish2DMode, false);
	TestEqual(TEXT("Default SkirmishRealtimeMode"), WormGI->SkirmishRealtimeMode, false);

	// 2. Simuliere MainMenu → GameInstance Parameter-Setzung.
	WormGI->SkirmishTeamCount = 4;
	WormGI->SkirmishWormsPerTeam = 5;
	WormGI->Skirmish2DMode = true;
	WormGI->SkirmishRealtimeMode = true;
	WormGI->SkirmishLevelMap = TEXT("/Game/Maps/TestIsland");

	TestEqual(TEXT("TeamCount set"), WormGI->SkirmishTeamCount, 4);
	TestEqual(TEXT("WormsPerTeam set"), WormGI->SkirmishWormsPerTeam, 5);
	TestEqual(TEXT("2DMode set"), WormGI->Skirmish2DMode, true);
	TestEqual(TEXT("RealtimeMode set"), WormGI->SkirmishRealtimeMode, true);
	TestEqual(TEXT("LevelMap set"), WormGI->SkirmishLevelMap, FString(TEXT("/Game/Maps/TestIsland")));

	// 3. GameMode public flags existieren und defaults korrekt.
	AWormGameMode* GM = NewObject<AWormGameMode>();
	TestNotNull(TEXT("GameMode created"), GM);
	TestEqual(TEXT("GM default bIs2DModeActive"), GM->bIs2DModeActive, false);
	TestEqual(TEXT("GM default bIsRealTimeModeActive"), GM->bIsRealTimeModeActive, false);

	// 4. Cast-Check: GameInstance → WormGameInstance.
	UGameInstance* BaseGI = WormGI;
	UWormGameInstance* CastedGI = Cast<UWormGameInstance>(BaseGI);
	TestNotNull(TEXT("Cast UGameInstance → UWormGameInstance"), CastedGI);
	TestEqual(TEXT("Casted TeamCount"), CastedGI->SkirmishTeamCount, 4);

	return true;
}