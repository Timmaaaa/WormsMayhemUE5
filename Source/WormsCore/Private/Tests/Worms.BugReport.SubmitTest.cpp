#include "Misc/AutomationTest.h"
#include "BugReport/WormBugReportSubsystem.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformFilemanager.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsBugReportSubmitTest,
	"Worms.BugReport.Submit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsBugReportSubmitTest::RunTest(const FString& Parameters)
{
	UGameInstance* TestGameInstance = NewObject<UGameInstance>();
	UWormBugReportSubsystem* Subsystem = NewObject<UWormBugReportSubsystem>(TestGameInstance);
	if (!TestTrue(TEXT("Subsystem instanziiert"), Subsystem != nullptr))
	{
		return false;
	}

	FSubsystemCollectionBase* DummyCollection = nullptr;
	Subsystem->Initialize(*DummyCollection);

	// Delegate zaehlen.
	int32 BroadcastCount = 0;
	bool bLastSuccess = false;
	Subsystem->OnBugReportSent.AddLambda([&BroadcastCount, &bLastSuccess](bool bSuccess)
	{
		++BroadcastCount;
		bLastSuccess = bSuccess;
	});

	// Kein Endpoint konfiguriert -> lokales Paket + Broadcast(false).
	Subsystem->DeveloperEndpoint = TEXT("");
	Subsystem->SubmitBugReport(TEXT("Smoke-Test"), TEXT("UI"));

	TestEqual(TEXT("Broadcast genau einmal"), BroadcastCount, 1);
	TestFalse(TEXT("Offline-Fallback meldet false"), bLastSuccess);

	// Paket-Ordner wurde erzeugt (Report_* mit Timestamp).
	const FString BugReportsDir = FPaths::ProjectSavedDir() / TEXT("BugReports");
	TestTrue(TEXT("BugReports-Ordner existiert"), IFileManager::Get().DirectoryExists(*BugReportsDir));

	TArray<FString> Entries;
	IFileManager::Get().FindFiles(Entries, *(BugReportsDir / TEXT("Report_*")), false, true);
	TestTrue(TEXT("Mindestens ein Report-Paket erzeugt"), Entries.Num() > 0);

	return true;
}

#endif