#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WormBugReportSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnBugReportSent, bool);

class AWormGameMode;

/**
 * P1.4: Bug-Report-Funktion (Direkt-Feedback an den Entwickler).
 * - In-Game-Trigger (F12 / Pause-Menue): RequestBugReport()
 * - Automatisches Diagnose-Paket: Saved/BugReports/Report_<Timestamp>/ mit
 *   Context-JSON (Build-Version, Map, Turn-Phase, Wind, Mods, Seed),
 *   Log-Kopie und Viewport-Screenshot.
 * - Direkt-Uebermittlung: asynchroner HTTP-POST (FHttpModule) an konfigurierbaren
 *   Developer-Endpoint; Offline-Fallback bleibt das lokale Paket + Ordner-oeffnen.
 */
UCLASS()
class WORMSCORE_API UWormBugReportSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Erzeugt ein Diagnose-Paket (JSON + Log + Screenshot) und gibt den Paket-Pfad zurueck. */
	FString BuildReportPackage(const FString& Description, const FString& Category);

	/** Baut das Paket und sendet es asynchron per HTTP-POST; OnBugReportSent feuert am Ende. */
	void SubmitBugReport(const FString& Description, const FString& Category);

	/** In-Game-Trigger (F12): Paket bauen + Submit. */
	void RequestBugReport();

	/** Oeffnet den BugReports-Ordner im Explorer (Offline-Fallback). */
	void OpenBugReportsFolder();

	/** Konfigurierbarer Developer-Endpoint (leer = nur lokales Paket). */
	UPROPERTY(EditAnywhere, Category = "BugReport")
	FString DeveloperEndpoint;

	/** Categories: Gameplay, Physik/Voxel, UI, Modding, Crash/Performance. */
	UPROPERTY(EditAnywhere, Category = "BugReport")
	TArray<FString> AllowedCategories;

	FOnBugReportSent OnBugReportSent;

	/** Test-Hook: Paket-Builder ohne World/Viewport. */
	FString BuildContextJson(const FString& Description, const FString& Category, const FString& OutputDir) const;

private:
	/** Kopiert den Spiel-Log ins Paket. */
	void CopyLogToPackage(const FString& PackageDir) const;

	/** Requested einen Viewport-Screenshot (best-effort, null falls kein Viewport). */
	void RequestScreenshotToPackage(const FString& PackageDir) const;

	/** Broadcastet OnBugReportSent (Helper fuer Early-Returns). */
	void OnBugReportBroadcastInternal(bool bSuccess);

	FString LastPackageDir;
	bool bSubmitInFlight = false;
};