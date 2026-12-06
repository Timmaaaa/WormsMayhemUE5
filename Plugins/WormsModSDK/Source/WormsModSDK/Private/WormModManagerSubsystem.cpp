#include "WormModManagerSubsystem.h"
#include "Engine/AssetManager.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "IPlatformFilePak.h"
#include "WormModManifest.h"

void UWormModManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	AssetManager = UAssetManager::GetIfInitialized();

	ScanAndLoadMods();
}

void UWormModManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

void UWormModManagerSubsystem::ScanAndLoadMods()
{
	const FString ModsDir = FPaths::ProjectDir() / TEXT("Mods");
	if (!FPlatformFileManager::Get().GetPlatformFile().DirectoryExists(*ModsDir))
	{
		return;
	}

	TArray<FString> ModDirs;
	FPlatformFileManager::Get().GetPlatformFile().IterateDirectory(*ModsDir,
		[&ModDirs](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
		{
			if (bIsDirectory)
			{
				ModDirs.Add(FilenameOrDirectory);
			}
			return true;
		});

	for (const FString& ModDir : ModDirs)
	{
		const FString ManifestPath = FPaths::Combine(ModDir, TEXT("mod.json"));
		if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*ManifestPath))
		{
			continue;
		}

		FString ManifestJson;
		if (!FFileHelper::LoadFileToString(ManifestJson, *ManifestPath))
		{
			UE_LOG(LogTemp, Warning, TEXT("Mod manifest could not be read: %s"), *ManifestPath);
			continue;
		}

		TSharedPtr<FJsonObject> ManifestObj;
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ManifestJson);
		if (FJsonSerializer::Deserialize(Reader, ManifestObj) && ManifestObj.IsValid())
		{
			FWormModManifest Manifest;
			ManifestObj->TryGetStringField(TEXT("modId"), Manifest.ModId);
			ManifestObj->TryGetStringField(TEXT("displayName"), Manifest.DisplayName);
			ManifestObj->TryGetStringField(TEXT("version"), Manifest.Version);
			ManifestObj->TryGetStringField(TEXT("author"), Manifest.Author);
			ManifestObj->TryGetNumberField(TEXT("loadOrder"), Manifest.LoadOrder);

			UE_LOG(LogTemp, Log, TEXT("Loaded Mod: %s v%s"), *Manifest.DisplayName, *Manifest.Version);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Mod manifest JSON invalid: %s"), *ManifestPath);
		}

		MountPakFiles(ModDir);
	}
}

void UWormModManagerSubsystem::MountPakFiles(const FString& ModPath)
{
	TArray<FString> PakFiles;
	FPlatformFileManager::Get().GetPlatformFile().FindFiles(PakFiles, *ModPath, TEXT("pak"));

	for (const FString& PakFile : PakFiles)
	{
		const FString PakFilePath = FPaths::Combine(ModPath, PakFile);

		FPakPlatformFile* PakPlatformFile = new FPakPlatformFile();
		IPlatformFile* InnerPlatformFile = &FPlatformFileManager::Get().GetPlatformFile();
		if (!PakPlatformFile->Initialize(InnerPlatformFile, TEXT("")))
		{
			delete PakPlatformFile;
			UE_LOG(LogTemp, Error, TEXT("Failed to initialize Pak platform file: %s"), *PakFilePath);
			continue;
		}

		if (PakPlatformFile->Mount(*PakFilePath, 0, *ModPath))
		{
			const bool bInserted = FPlatformFileManager::Get().InsertPlatformFile(PakPlatformFile);
			const bool bTopmostIsPak = (&FPlatformFileManager::Get().GetPlatformFile()) == PakPlatformFile;
			UE_LOG(LogTemp, Log, TEXT("Mounted Pak File: %s (Inserted=%d, TopmostIsPak=%d)"),
				*PakFilePath, bInserted ? 1 : 0, bTopmostIsPak ? 1 : 0);
		}
		else
		{
			delete PakPlatformFile;
			UE_LOG(LogTemp, Error, TEXT("Failed to mount Pak file: %s"), *PakFilePath);
		}
	}
}