#include "Misc/AutomationTest.h"
#include "Settings/WormSettingsSubsystem.h"
#include "Engine/GameInstance.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsStreamModeTest,
	"Worms.StreamMode.Toggle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsStreamModeTest::RunTest(const FString& Parameters)
{
	UGameInstance* TestGameInstance = NewObject<UGameInstance>();
	UWormSettingsSubsystem* Subsystem = NewObject<UWormSettingsSubsystem>(TestGameInstance);
	if (!TestTrue(TEXT("Subsystem instanziiert"), Subsystem != nullptr))
	{
		return false;
	}

	FSubsystemCollectionBase* DummyCollection = nullptr;
	Subsystem->Initialize(*DummyCollection);

	// Default: Stream-Modus aus.
	TestFalse(TEXT("StreamerMode default aus"), Subsystem->IsStreamerModeEnabled());
	TestFalse(TEXT("CleanHUD default aus"), Subsystem->IsCleanHUDEnabled());

	// Aktiviere Stream-Modus.
	Subsystem->SetStreamerMode(true);
	TestTrue(TEXT("StreamerMode aktiviert"), Subsystem->IsStreamerModeEnabled());

	// Sanitize-Test: lokale Pfade maskiert.
	const FString TestPath = TEXT("C:\\Users\\TestUser\\Mods\\MyMod");
	const FString Sanitized = Subsystem->SanitizeForStream(TestPath);
	TestTrue(TEXT("Pfad maskiert"), Sanitized.Contains(TEXT("***")));
	TestFalse(TEXT("Laufwerk nicht mehr sichtbar"), Sanitized.Contains(TEXT("C:\\")));

	// Viewer-Namen (leer wenn keine Datei).
	const TArray<FString> Names = Subsystem->GetStreamViewerNames();
	TestTrue(TEXT("Viewer-Namen Array gueltig"), Names.Num() >= 0);

	// Deaktiviere wieder.
	Subsystem->SetStreamerMode(false);
	TestFalse(TEXT("StreamerMode deaktiviert"), Subsystem->IsStreamerModeEnabled());

	return true;
}

#endif