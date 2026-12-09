#include "Misc/AutomationTest.h"
#include "BugReport/WormBugReportSubsystem.h"
#include "Engine/GameInstance.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFilemanager.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsBugReportPackageTest,
	"Worms.BugReport.Package",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsBugReportPackageTest::RunTest(const FString& Parameters)
{
	UGameInstance* TestGameInstance = NewObject<UGameInstance>();
	UWormBugReportSubsystem* Subsystem = NewObject<UWormBugReportSubsystem>(TestGameInstance);
	if (!TestTrue(TEXT("Subsystem instanziiert"), Subsystem != nullptr))
	{
		return false;
	}

	FSubsystemCollectionBase* DummyCollection = nullptr;
	Subsystem->Initialize(*DummyCollection);

	// Kategorie-Fallback pruefen.
	TestTrue(TEXT("Kategorien gefüllt"), Subsystem->AllowedCategories.Contains(TEXT("Gameplay")));
	TestTrue(TEXT("Kategorie Crash/Performance gefüllt"), Subsystem->AllowedCategories.Contains(TEXT("Crash/Performance")));

	// Kontext-JSON in temporaerem Ordner bauen.
	const FString TempDir = FPaths::ProjectSavedDir() / TEXT("BugReports/AutomationTest");
	IFileManager::Get().MakeDirectory(*TempDir, true);

	const FString Json = Subsystem->BuildContextJson(TEXT("Test-Bug"), TEXT("Unbekannt"), TempDir);
	TestTrue(TEXT("JSON nicht leer"), Json.Len() > 0);

	// JSON parsen.
	TSharedPtr<FJsonObject> Parsed;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	const bool bDeserialized = FJsonSerializer::Deserialize(Reader, Parsed);
	TestTrue(TEXT("JSON valide"), bDeserialized);
	TestTrue(TEXT("Feld description"), Parsed->HasField(TEXT("description")));
	TestEqual(TEXT("Description-Wert"), Parsed->GetStringField(TEXT("description")), FString(TEXT("Test-Bug")));
	// Unbekannte Kategorie faellt auf Gameplay zurueck.
	TestEqual(TEXT("Kategorie-Fallback"), Parsed->GetStringField(TEXT("category")), FString(TEXT("Gameplay")));
	TestTrue(TEXT("Feld version"), Parsed->HasField(TEXT("version")));
	TestTrue(TEXT("Feld game"), Parsed->HasField(TEXT("game")));

	// Cleanup.
	IFileManager::Get().DeleteDirectory(*TempDir, false, true);
	return true;
}

#endif