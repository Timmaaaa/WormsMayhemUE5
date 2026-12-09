#include "BugReport/WormBugReportSubsystem.h"
#include "GameMode/WormGameMode.h"
#include "Turn/WormTurnStateMachine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "HAL/PlatformFilemanager.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

void UWormBugReportSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (AllowedCategories.IsEmpty())
	{
		AllowedCategories = {
			TEXT("Gameplay"),
			TEXT("Physik/Voxel"),
			TEXT("UI"),
			TEXT("Modding"),
			TEXT("Crash/Performance")
		};
	}
}

FString UWormBugReportSubsystem::BuildContextJson(const FString& Description, const FString& Category, const FString& OutputDir) const
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

	Root->SetStringField(TEXT("version"), FApp::GetBuildVersion());
	Root->SetStringField(TEXT("engine"), FEngineVersion::Current().ToString());
	Root->SetStringField(TEXT("timestamp"), FDateTime::Now().ToString(TEXT("%Y-%m-%dT%H:%M:%S")));
	Root->SetStringField(TEXT("description"), Description);
	Root->SetStringField(TEXT("category"), AllowedCategories.Contains(Category) ? Category : TEXT("Gameplay"));
	Root->SetStringField(TEXT("output_dir"), OutputDir);

	TSharedRef<FJsonObject> GameContext = MakeShared<FJsonObject>();
	if (const UWorld* World = GEngine ? GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr : nullptr)
	{
		GameContext->SetStringField(TEXT("map"), World->GetMapName());

		if (const AWormGameMode* GameMode = World->GetAuthGameMode<AWormGameMode>())
		{
			GameContext->SetStringField(TEXT("turn_phase"), GameMode->GetCurrentPhaseTag().ToString());
			GameContext->SetNumberField(TEXT("completed_turns"), GameMode->GetCompletedTurnCount());
			GameContext->SetNumberField(TEXT("water_z"), GameMode->GetCurrentWaterZ());

			const FVector Wind = GameMode->WindVelocity;
			TSharedRef<FJsonObject> WindObj = MakeShared<FJsonObject>();
			WindObj->SetNumberField(TEXT("x"), Wind.X);
			WindObj->SetNumberField(TEXT("y"), Wind.Y);
			WindObj->SetNumberField(TEXT("z"), Wind.Z);
			GameContext->SetObjectField(TEXT("wind"), WindObj);

			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				GameContext->SetStringField(TEXT("player_position"), PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation().ToString() : FVector::ZeroVector.ToString());
			}
		}
	}
	Root->SetObjectField(TEXT("game"), GameContext);

	TSharedRef<FJsonObject> ModsObj = MakeShared<FJsonObject>();
	ModsObj->SetArrayField(TEXT("loaded"), TArray<TSharedPtr<FJsonValue>>());
	Root->SetObjectField(TEXT("mods"), ModsObj);

	FString JsonOut;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&JsonOut);
	FJsonSerializer::Serialize(Root, Writer);
	Writer->Close();

	return JsonOut;
}

void UWormBugReportSubsystem::CopyLogToPackage(const FString& PackageDir) const
{
	const FString LogSource = FPaths::ProjectSavedDir() / TEXT("Logs/WormsMayhem.log");
	const FString LogTarget = PackageDir / TEXT("WormsMayhem.log");
	IFileManager::Get().Copy(*LogTarget, *LogSource);
}

void UWormBugReportSubsystem::RequestScreenshotToPackage(const FString& PackageDir) const
{
	UWorld* World = GEngine ? GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr : nullptr;
	if (!World)
	{
		return;
	}

	const FString ScreenshotPath = PackageDir / TEXT("Screenshot.png");
	FScreenshotRequest::RequestScreenshot(ScreenshotPath, false, false);
}

FString UWormBugReportSubsystem::BuildReportPackage(const FString& Description, const FString& Category)
{
	const FString Timestamp = FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
	const FString PackageDir = FPaths::ProjectSavedDir() / TEXT("BugReports") / FString::Printf(TEXT("Report_%s"), *Timestamp);

	IFileManager::Get().MakeDirectory(*PackageDir, true);
	LastPackageDir = PackageDir;

	const FString Json = BuildContextJson(Description, Category, PackageDir);
	FFileHelper::SaveStringToFile(Json, *(PackageDir / TEXT("context.json")));

	CopyLogToPackage(PackageDir);
	RequestScreenshotToPackage(PackageDir);

	UE_LOG(LogTemp, Log, TEXT("WormBugReport: Paket erzeugt unter %s"), *PackageDir);
	return PackageDir;
}

void UWormBugReportSubsystem::SubmitBugReport(const FString& Description, const FString& Category)
{
	const FString PackageDir = BuildReportPackage(Description, Category);

	if (DeveloperEndpoint.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("WormBugReport: Kein Endpoint konfiguriert — lokales Paket unter %s"), *PackageDir);
		OnBugReportBroadcastInternal(false);
		return;
	}

	if (bSubmitInFlight)
	{
		return;
	}
	bSubmitInFlight = true;

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(DeveloperEndpoint);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));

	const FString Payload = FString::Printf(TEXT("{\"package\":\"%s\",\"description\":\"%s\",\"category\":\"%s\"}"),
		*PackageDir, *Description, *Category);
	Request->SetContentAsString(Payload);

	TWeakObjectPtr<UWormBugReportSubsystem> WeakThis = this;
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis](FHttpRequestPtr Req, FHttpResponsePtr Resp, bool bConnectedSucceeded)
		{
			if (!WeakThis.IsValid())
			{
				return;
			}
			WeakThis->bSubmitInFlight = false;
			const bool bSuccess = bConnectedSucceeded && Resp.IsValid() && EHttpResponseCodes::IsOk(Resp->GetResponseCode());
			UE_LOG(LogTemp, Log, TEXT("WormBugReport: POST %s (Code %d)"), bSuccess ? TEXT("OK") : TEXT("FAILED"), Resp.IsValid() ? Resp->GetResponseCode() : -1);
			WeakThis->OnBugReportSent.Broadcast(bSuccess);
		});

	Request->ProcessRequest();
}

void UWormBugReportSubsystem::OnBugReportBroadcastInternal(bool bSuccess)
{
	OnBugReportSent.Broadcast(bSuccess);
}

void UWormBugReportSubsystem::RequestBugReport()
{
	SubmitBugReport(TEXT("In-Game-Trigger (F12)"), TEXT("Gameplay"));
}

void UWormBugReportSubsystem::OpenBugReportsFolder()
{
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("BugReports");
	IFileManager::Get().MakeDirectory(*Folder, true);
	FPlatformProcess::ExploreFolder(*Folder);
}