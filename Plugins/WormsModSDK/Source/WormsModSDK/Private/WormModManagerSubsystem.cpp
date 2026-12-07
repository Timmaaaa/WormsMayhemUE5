#include "WormModManagerSubsystem.h"
#include "Engine/AssetManager.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "JsonObjectConverter.h"
#include "IPlatformFilePak.h"
#include "WormModManifest.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadRegistry.h"
#include "Turn/WormSchemeAsset.h"
#include "UObject/SavePackage.h"

void UWormModManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	AssetManager = UAssetManager::GetIfInitialized();

	PayloadRegistry = NewObject<UWormPayloadRegistry>(this);
	PayloadRegistry->Initialize();

	LoadMods();
}

void UWormModManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();

	WeaponDefinitions.Empty();
	ModWeapons.Empty();
	SchemeAssets.Empty();
	PayloadRegistry = nullptr;
}

void UWormModManagerSubsystem::LoadMods()
{
	ScanAndLoadMods();
}

UWormWeaponDefinition* UWormModManagerSubsystem::GetWeaponDefinition(const FString& WeaponId) const
{
	UWormWeaponDefinition* const* Found = WeaponDefinitions.Find(WeaponId);
	if (Found)
	{
		return *Found;
	}
	return nullptr;
}

TArray<UWormWeaponDefinition*> UWormModManagerSubsystem::GetAllWeaponDefinitions() const
{
	TArray<UWormWeaponDefinition*> Result;
	WeaponDefinitions.GenerateValueArray(Result);
	return Result;
}

UWormSchemeAsset* UWormModManagerSubsystem::GetScheme(const FString& SchemeId) const
{
	UWormSchemeAsset* const* Found = SchemeAssets.Find(SchemeId);
	return Found ? *Found : nullptr;
}

TArray<UWormSchemeAsset*> UWormModManagerSubsystem::GetAllSchemes() const
{
	TArray<UWormSchemeAsset*> Result;
	SchemeAssets.GenerateValueArray(Result);
	return Result;
}

bool UWormModManagerSubsystem::ApplyPayloadOverride(const TSharedPtr<FJsonObject>& OverrideObj, FInstancedStruct& Payload) const
{
	const FWormPayloadEffect* Effect = Payload.GetPtr<FWormPayloadEffect>();
	if (!Effect)
	{
		return false;
	}

	const UScriptStruct* PayloadStruct = Payload.GetScriptStruct();
	if (!PayloadStruct)
	{
		return false;
	}

	FText FailReason;
	return FJsonObjectConverter::JsonObjectToUStruct(
		OverrideObj.ToSharedRef(), PayloadStruct, Payload.GetMutablePtr<FWormPayloadEffect>(),
		0, 0, /*bStrictMode=*/false, &FailReason);
}

void UWormModManagerSubsystem::ApplyPayloadOverrides(const TSharedPtr<FJsonObject>& OverrideObj, UWormWeaponDefinition* Definition)
{
	if (!Definition || !PayloadRegistry || !OverrideObj.IsValid())
	{
		return;
	}

	for (const auto& Pair : OverrideObj->Values)
	{
		const TSharedPtr<FJsonValue>& Value = Pair.Value;
		const TSharedPtr<FJsonObject>* PayloadObj = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(PayloadObj))
		{
			UE_LOG(LogTemp, Warning, TEXT("Payload override entry '%s' is not a JSON object — skipped"), *Pair.Key);
			continue;
		}

		const FString PayloadName(Pair.Key);

		// Validierung: Payload-Typ muss in der Registry registriert sein
		if (!PayloadRegistry->GetRegisteredPayloadNames().Contains(PayloadName))
		{
			UE_LOG(LogTemp, Warning, TEXT("Unknown payload type in override: %s — skipped"), *PayloadName);
			continue;
		}

		FInstancedStruct BuiltPayload;
		if (!PayloadRegistry->BuildPayload(PayloadName, BuiltPayload))
		{
			UE_LOG(LogTemp, Warning, TEXT("Payload builder failed for override: %s — skipped"), *PayloadName);
			continue;
		}

		if (!ApplyPayloadOverride(*PayloadObj, BuiltPayload))
		{
			UE_LOG(LogTemp, Warning, TEXT("Payload override produced no changes: %s"), *PayloadName);
		}

		Definition->OnDetonatePayloads.Add(BuiltPayload);
		UE_LOG(LogTemp, Log, TEXT("Applied payload override '%s'"), *PayloadName);
	}
}

void UWormModManagerSubsystem::ParseSchemeManifest(const TSharedPtr<FJsonObject>& SchemeObj)
{
	FString SchemeId;
	FString DisplayName;
	SchemeObj->TryGetStringField(TEXT("schemeId"), SchemeId);
	SchemeObj->TryGetStringField(TEXT("displayName"), DisplayName);

	if (SchemeId.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Scheme manifest entry without schemeId skipped"));
		return;
	}

	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GetTransientPackage(), UWormSchemeAsset::StaticClass());
	if (!Scheme)
	{
		return;
	}


	double TurnTime = 45.0;
	double RetreatTime = 10.0;
	double GravityScale = 1.0;
	double FallDamageMultiplier = 1.0;
	SchemeObj->TryGetNumberField(TEXT("turnTimeSeconds"), TurnTime);
	SchemeObj->TryGetNumberField(TEXT("retreatTimeSeconds"), RetreatTime);
	SchemeObj->TryGetNumberField(TEXT("gravityScale"), GravityScale);
	SchemeObj->TryGetNumberField(TEXT("fallDamageMultiplier"), FallDamageMultiplier);

	// Safe-Clamping: fehlerhafte Mods duerfen das Spiel nicht zum Absturz bringen
	Scheme->TurnTimeSeconds = static_cast<float>(FMath::Clamp(TurnTime, 5.0, 600.0));
	Scheme->RetreatTimeSeconds = static_cast<float>(FMath::Clamp(RetreatTime, 0.0, 120.0));
	Scheme->GravityScale = static_cast<float>(FMath::Clamp(GravityScale, 0.1, 5.0));
	Scheme->FallDamageMultiplier = static_cast<float>(FMath::Clamp(FallDamageMultiplier, 0.0, 10.0));

	if (TurnTime < 0.0 || RetreatTime < 0.0 || GravityScale <= 0.0 || FallDamageMultiplier < 0.0)
	{
		UE_LOG(LogTemp, Warning, TEXT("Scheme '%s' enthaelt ungültige Werte (clamped): turn=%.2f retreat=%.2f gravity=%.2f fallDmg=%.2f"),
			*SchemeId, TurnTime, RetreatTime, GravityScale, FallDamageMultiplier);
	}

	SchemeAssets.Add(SchemeId, Scheme);
	UE_LOG(LogTemp, Log, TEXT("Registered scheme: %s"), *SchemeId);
}

void UWormModManagerSubsystem::ParseWeaponManifest(const TSharedPtr<FJsonObject>& WeaponObj)
{
	FString WeaponId;
	FString DisplayName;
	FString BaseWeaponAsset;
	double WindInfluence = 1.0;
	const TSharedPtr<FJsonObject>* OverrideObj = nullptr;

	WeaponObj->TryGetStringField(TEXT("weaponId"), WeaponId);
	WeaponObj->TryGetStringField(TEXT("displayName"), DisplayName);
	WeaponObj->TryGetStringField(TEXT("baseWeaponAsset"), BaseWeaponAsset);
	WeaponObj->TryGetNumberField(TEXT("windInfluence"), WindInfluence);
	// 'onDetonatePayloads' ist der kanonische Name, 'payloadOverrides' der Alias
	if (!WeaponObj->TryGetObjectField(TEXT("onDetonatePayloads"), OverrideObj))
	{
		WeaponObj->TryGetObjectField(TEXT("payloadOverrides"), OverrideObj);
	}

	UE_LOG(LogTemp, Log, TEXT("Parsing weapon manifest: %s (base: %s)"), *WeaponId, *BaseWeaponAsset);

	// Attempt to load base weapon asset
	UWormWeaponDefinition* BaseDefinition = nullptr;
	if (!BaseWeaponAsset.IsEmpty())
	{
		FSoftObjectPath AssetPath(BaseWeaponAsset);
		BaseDefinition = Cast<UWormWeaponDefinition>(AssetPath.TryLoad());
		
		if (BaseDefinition)
		{
			UE_LOG(LogTemp, Log, TEXT("Successfully loaded base weapon: %s"), *BaseWeaponAsset);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Failed to load base weapon asset: %s"), *BaseWeaponAsset);
		}
	}

	UWormWeaponDefinition* Definition = BaseDefinition;

	// Create a copy or use the base definition
	if (Definition)
	{
		if (Definition->DisplayName.IsEmpty() && !DisplayName.IsEmpty())
		{
			Definition->DisplayName = FText::FromString(DisplayName);
		}
		WeaponDefinitions.Add(WeaponId, Definition);
		UE_LOG(LogTemp, Log, TEXT("Registered weapon definition: %s"), *WeaponId);
	}
	else
	{
		// Create a minimal definition if base asset not available
		Definition = NewObject<UWormWeaponDefinition>(GetTransientPackage(), UWormWeaponDefinition::StaticClass());
		if (Definition)
		{
			Definition->DisplayName = FText::FromString(DisplayName);
			Definition->WindInfluence = static_cast<float>(WindInfluence);
			WeaponDefinitions.Add(WeaponId, Definition);
			UE_LOG(LogTemp, Log, TEXT("Created stub weapon definition: %s"), *WeaponId);
		}
	}

	if (Definition && OverrideObj)
	{
		ApplyPayloadOverrides(*OverrideObj, Definition);
	}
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

			// Parse weapons array if present
			const TArray<TSharedPtr<FJsonValue>>* WeaponsArray;
			if (ManifestObj->TryGetArrayField(TEXT("weapons"), WeaponsArray))
			{
				for (const TSharedPtr<FJsonValue>& WeaponValue : *WeaponsArray)
				{
					const TSharedPtr<FJsonObject>* WeaponObj;
					if (WeaponValue->TryGetObject(WeaponObj))
					{
						ParseWeaponManifest(*WeaponObj);
					}
				}
			}

			// Parse schemes array if present
			const TArray<TSharedPtr<FJsonValue>>* SchemesArray;
			if (ManifestObj->TryGetArrayField(TEXT("schemes"), SchemesArray))
			{
				for (const TSharedPtr<FJsonValue>& SchemeValue : *SchemesArray)
				{
					const TSharedPtr<FJsonObject>* SchemeObj;
					if (SchemeValue->TryGetObject(SchemeObj))
					{
						ParseSchemeManifest(*SchemeObj);
					}
				}
			}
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