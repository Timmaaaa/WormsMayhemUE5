#include "WormModManagerSubsystem.h"
#include "Engine/AssetManager.h"
#include "Modules/ModuleManager.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Internationalization/Text.h"
#include "HAL/PlatformFileManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "JsonObjectConverter.h"
#include "IPlatformFilePak.h"
#include "WormModManifest.h"
#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadRegistry.h"
#include "Turn/WormSchemeAsset.h"
#include "UObject/SavePackage.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"

void UWormModManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	AssetManager = UAssetManager::GetIfInitialized();

	PayloadRegistry = NewObject<UWormPayloadRegistry>(this);
	PayloadRegistry->Initialize();

	// Mod-Assets (und Pak-Dateien) muessen vor dem ersten AssetLoad im Editor geladen werden.
	// Der Engine-Load (ueber UAssetManager / Scan) haengt sonst am pakierten AssetRegistry.
	FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().ScanPathsSynchronous(
		TArray<FString>{ FPaths::ProjectContentDir() }, /*bForceRefresh=*/true);

	// Pak-Dateien vor dem AssetManager-Scan (LoadMods) mounten, damit die Assets im AssetRegistry landen.
	MountPakFiles();

	LoadMods();
}

void UWormModManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();

	// Gemountete Pak-Dateien vor dem Shutdown entfernen. Bleiben die FPakPlatformFile-
	// Instanzen im PlatformFileManager haengen, assertiert die Engine beim Shutdown
	// ("FoundElement == PlatformFileToRemove" in PlatformFileManager.cpp).
	// RemovePlatformFile ist laut Header nach Engine-Init heikel, aber noetig:
	// ohne Removal stirbt die Instanz waehrend des PakFile-Teardowns und assertiert.
	UnmountPakFiles();

	WeaponDefinitions.Empty();
	ModWeapons.Empty();
	SchemeAssets.Empty();
	VoicebankManifests.Empty();
	PayloadRegistry = nullptr;
}

void UWormModManagerSubsystem::LoadMods()
{
	ScanAndLoadMods();
}

TArray<FWormModManifest> UWormModManagerSubsystem::GetAllManifests() const
{
	TArray<FWormModManifest> Result;
	ModManifests.GenerateValueArray(Result);
	return Result;
}

const FWormModManifest* UWormModManagerSubsystem::GetManifest(const FString& ModId) const
{
	return ModManifests.Find(ModId);
}

void UWormModManagerSubsystem::SetModEnabled(const FString& ModId, bool bEnabled)
{
	ModEnabledState.Add(ModId, bEnabled);
}

bool UWormModManagerSubsystem::IsModEnabled(const FString& ModId) const
{
	const bool* Found = ModEnabledState.Find(ModId);
	return Found ? *Found : true; // default: enabled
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

	// P5.3: 2D-Modus-Flags aus mod.json.
	bool bIs2DMode = false;
	SchemeObj->TryGetBoolField(TEXT("is2DMode"), bIs2DMode);
	double PlaneY = 0.0;
	SchemeObj->TryGetNumberField(TEXT("planeY"), PlaneY);
	double CameraDistance2D = 1800.0;
	SchemeObj->TryGetNumberField(TEXT("cameraDistance2D"), CameraDistance2D);

	// P2.4: Echtzeit-Modus-Flags aus mod.json.
	bool bIsRealTimeMode = false;
	SchemeObj->TryGetBoolField(TEXT("isRealTimeMode"), bIsRealTimeMode);
	double WeaponCooldownMultiplier = 1.0;
	SchemeObj->TryGetNumberField(TEXT("weaponCooldownMultiplier"), WeaponCooldownMultiplier);
	double RealTimeMatchDurationSeconds = 300.0;
	SchemeObj->TryGetNumberField(TEXT("realTimeMatchDurationSeconds"), RealTimeMatchDurationSeconds);
	double RealTimeRespawnLives = 3.0;
	SchemeObj->TryGetNumberField(TEXT("realTimeRespawnLives"), RealTimeRespawnLives);
	double SuddenDeathTimeSeconds = 120.0;
	SchemeObj->TryGetNumberField(TEXT("suddenDeathTimeSeconds"), SuddenDeathTimeSeconds);

	// Safe-Clamping: fehlerhafte Mods duerfen das Spiel nicht zum Absturz bringen
	Scheme->TurnTimeSeconds = static_cast<float>(FMath::Clamp(TurnTime, 5.0, 600.0));
	Scheme->RetreatTimeSeconds = static_cast<float>(FMath::Clamp(RetreatTime, 0.0, 120.0));
	Scheme->GravityScale = static_cast<float>(FMath::Clamp(GravityScale, 0.1, 5.0));
	Scheme->FallDamageMultiplier = static_cast<float>(FMath::Clamp(FallDamageMultiplier, 0.0, 10.0));

	// P5.3: 2D-Modus-Werte anwenden (Safe-Clamping fuer PlaneY/Abstand).
	Scheme->bIs2DMode = bIs2DMode;
	Scheme->PlaneY = static_cast<float>(FMath::Clamp(PlaneY, -100000.0, 100000.0));
	Scheme->CameraDistance2D = static_cast<float>(FMath::Clamp(CameraDistance2D, 400.0, 10000.0));

	// P2.4: Echtzeit-Modus-Werte anwenden (Safe-Clamping).
	Scheme->bIsRealTimeMode = bIsRealTimeMode;
	Scheme->WeaponCooldownMultiplier = static_cast<float>(FMath::Clamp(WeaponCooldownMultiplier, 0.1, 10.0));
	Scheme->RealTimeMatchDurationSeconds = static_cast<float>(FMath::Clamp(RealTimeMatchDurationSeconds, 30.0, 3600.0));
	Scheme->RealTimeRespawnLives = static_cast<int32>(FMath::Clamp(RealTimeRespawnLives, 0.0, 99.0));
	Scheme->SuddenDeathTimeSeconds = static_cast<float>(FMath::Clamp(SuddenDeathTimeSeconds, 10.0, 600.0));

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

void UWormModManagerSubsystem::ParseVoicebankManifest(const TSharedPtr<FJsonObject>& VoicebankObj, const FString& ModDir, const FString& ModId)
{
	FString VoicebankId;
	VoicebankObj->TryGetStringField(TEXT("voicebankId"), VoicebankId);
	if (VoicebankId.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Voicebank manifest entry without voicebankId skipped"));
		return;
	}

	FWormVoicebankManifest Manifest;
	Manifest.VoicebankId = VoicebankId;
	Manifest.ModId = ModId;

	const TArray<TSharedPtr<FJsonValue>>* SlotsArray = nullptr;
	if (VoicebankObj->TryGetArrayField(TEXT("slots"), SlotsArray))
	{
		for (const TSharedPtr<FJsonValue>& SlotValue : *SlotsArray)
		{
			const TSharedPtr<FJsonObject>* SlotObj = nullptr;
			if (!SlotValue->TryGetObject(SlotObj) || !SlotObj->IsValid())
			{
				continue;
			}

			FWormVoicebankEntry Entry;
			(*SlotObj)->TryGetStringField(TEXT("eventTag"), Entry.EventTag);
			(*SlotObj)->TryGetStringField(TEXT("file"), Entry.RelativeFilePath);

			if (Entry.EventTag.IsEmpty() || Entry.RelativeFilePath.IsEmpty())
			{
				UE_LOG(LogTemp, Warning, TEXT("Voicebank '%s': unvollständiger Slot (eventTag/file) übersprungen"), *VoicebankId);
				continue;
			}

			// WAV-Datei direkt laden; fehlende Dateien sind ein Warning, kein Crash.
			const FString FullPath = FPaths::Combine(ModDir, Entry.RelativeFilePath);
			if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*FullPath))
			{
				UE_LOG(LogTemp, Warning, TEXT("Voicebank '%s': Audiodatei fehlt (%s) — Slot '%s' ohne Sound"),
					*VoicebankId, *Entry.RelativeFilePath, *Entry.EventTag);
				Manifest.Entries.Add(MoveTemp(Entry));
				continue;
			}

			Entry.SoundWave = LoadSoundWaveFromWavFile(FullPath, FString::Printf(TEXT("%s_%s"), *VoicebankId, *Entry.EventTag));
			if (!Entry.SoundWave)
			{
				UE_LOG(LogTemp, Warning, TEXT("Voicebank '%s': WAV konnte nicht geladen werden (%s)"), *VoicebankId, *FullPath);
			}

			Manifest.Entries.Add(MoveTemp(Entry));
		}
	}

	VoicebankManifests.Add(VoicebankId, MoveTemp(Manifest));
	UE_LOG(LogTemp, Log, TEXT("Registered voicebank: %s (%d Slots)"), *VoicebankId, VoicebankManifests[VoicebankId].Entries.Num());
}

const FWormVoicebankManifest* UWormModManagerSubsystem::GetVoicebank(const FString& VoicebankId) const
{
	return VoicebankManifests.Find(VoicebankId);
}

TArray<FString> UWormModManagerSubsystem::GetAllVoicebankIds() const
{
	TArray<FString> Result;
	VoicebankManifests.GetKeys(Result);
	return Result;
}

bool UWormModManagerSubsystem::PlayVoiceEvent(const FString& VoicebankId, const FString& EventTag,
	UObject* WorldContext, const FVector& Location) const
{
	const FWormVoicebankManifest* Manifest = VoicebankManifests.Find(VoicebankId);
	if (!Manifest)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayVoiceEvent: unbekannte Voicebank '%s'"), *VoicebankId);
		return false;
	}

	const FWormVoicebankEntry* Entry = Manifest->FindEntry(EventTag);
	if (!Entry || !Entry->SoundWave)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayVoiceEvent: Event '%s' in Voicebank '%s' nicht spielbar (fehlend/korrupt)"),
			*EventTag, *VoicebankId);
		return false;
	}

	UGameplayStatics::PlaySoundAtLocation(WorldContext, Entry->SoundWave, Location);
	return true;
}

USoundWave* UWormModManagerSubsystem::LoadSoundWaveFromWavFile(const FString& FilePath, const FString& SoundName)
{
	TArray<uint8> FileBytes;
	if (!FFileHelper::LoadFileToArray(FileBytes, *FilePath))
	{
		UE_LOG(LogTemp, Warning, TEXT("LoadSoundWaveFromWavFile: Datei nicht lesbar: %s"), *FilePath);
		return nullptr;
	}

	// RIFF/WAVE-Header parsen (44 Byte Standard-PCM-Chunk; variabler Chunk-Walk für Sicherheit).
	if (FileBytes.Num() < 12
		|| FMemory::Memcmp(FileBytes.GetData(), "RIFF", 4) != 0
		|| FMemory::Memcmp(FileBytes.GetData() + 8, "WAVE", 4) != 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("LoadSoundWaveFromWavFile: keine gültige WAV-Datei: %s"), *FilePath);
		return nullptr;
	}

	uint32 SampleRate = 0;
	uint16 NumChannels = 0;
	uint16 BitsPerSample = 0;
	uint32 PcmDataOffset = 0;
	uint32 PcmDataSize = 0;

	const int32 FileBytesNum = static_cast<int32>(FileBytes.Num());

	uint32 Pos = 12; // nach RIFF-Header + "WAVE"
	while (static_cast<int32>(Pos) + 8 <= FileBytesNum)
	{
		const char* ChunkId = reinterpret_cast<const char*>(FileBytes.GetData() + Pos);
		uint32 ChunkSize = *reinterpret_cast<const uint32*>(FileBytes.GetData() + Pos + 4);

		if (FMemory::Memcmp(ChunkId, "fmt ", 4) == 0 && static_cast<int32>(Pos) + 8 + 16 <= FileBytesNum)
		{
			const uint8* Fmt = FileBytes.GetData() + Pos + 8;
			// fmt-Chunk: AudioFormat(2) NumChannels(2) SampleRate(4) ByteRate(4) BlockAlign(2) BitsPerSample(2)
			const uint16 AudioFormat = *reinterpret_cast<const uint16*>(Fmt);
			if (AudioFormat != 1) // 1 = PCM; komprimiert wird abgelehnt
			{
				UE_LOG(LogTemp, Warning, TEXT("LoadSoundWaveFromWavFile: nur PCM unterstützt (Format %d): %s"), AudioFormat, *FilePath);
				return nullptr;
			}
			NumChannels = *reinterpret_cast<const uint16*>(Fmt + 2);
			SampleRate = *reinterpret_cast<const uint32*>(Fmt + 4);
			BitsPerSample = *reinterpret_cast<const uint16*>(Fmt + 14);
		}
		else if (FMemory::Memcmp(ChunkId, "data", 4) == 0)
		{
			PcmDataOffset = Pos + 8;
			PcmDataSize = ChunkSize;
		}

		Pos += 8 + ChunkSize + (ChunkSize & 1); // Chunks sind wort-gerichtet gepaddet
	}

	if (SampleRate == 0 || NumChannels == 0 || BitsPerSample == 0 || PcmDataSize == 0 || static_cast<int32>(PcmDataOffset) >= FileBytesNum)
	{
		UE_LOG(LogTemp, Warning, TEXT("LoadSoundWaveFromWavFile: fmt-/data-Chunk unvollständig: %s"), *FilePath);
		return nullptr;
	}

	const int32 BytesPerFrame = (BitsPerSample / 8) * NumChannels;
	if (BytesPerFrame <= 0 || PcmDataSize < static_cast<uint32>(BytesPerFrame))
	{
		return nullptr;
	}

	const int32 NumFrames = static_cast<int32>(PcmDataSize) / BytesPerFrame;
	const uint8* PcmDataPtr = FileBytes.GetData() + PcmDataOffset;

	// USoundWaveProcedural: Runtime-PCM via QueueAudio(). UE 5.8 kann rohes PCM
	// nicht aus CompressedData parsen; der procedural-Puffer liefert die Daten.
	USoundWaveProcedural* SoundWave = NewObject<USoundWaveProcedural>(
		GetTransientPackage(), USoundWaveProcedural::StaticClass(), *SoundName, RF_Transient);
	if (!SoundWave)
	{
		return nullptr;
	}

	SoundWave->SampleByteSize = BytesPerFrame;
	SoundWave->SetSampleRate(SampleRate);
	SoundWave->SetImportedSampleRate(SampleRate);
	SoundWave->NumChannels = NumChannels;
	SoundWave->SetNumFrames(NumFrames);
	// Duration ist private in USoundWave (UE 5.8); kein oeffentlicher Setter.
	// GetDuration() liefert 0 fuer procedural waves ohne explizites Duration-Set.
	// Die Frame-Anzahl ueber SetNumFrames/GetNumFrames ist der zuverlaessige Proxy.
	SoundWave->SoundGroup = SOUNDGROUP_Voice;

	// PCM-Daten in den Audio-FIFO der procedural wave kopieren.
	SoundWave->QueueAudio(PcmDataPtr, PcmDataSize);

	return SoundWave;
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

			// Store manifest for Mod-Manager panel (P1.2)
			if (!Manifest.ModId.IsEmpty())
			{
				Manifest.NetworkVersion = Manifest.Version;
				Manifest.ContentHash = ComputeModContentHash(ModDir);
				LocalModChecksums.Add(Manifest.ModId, Manifest.ContentHash);
				ModManifests.Add(Manifest.ModId, Manifest);
				// Initialize enabled state (default: true)
				if (!ModEnabledState.Contains(Manifest.ModId))
				{
					ModEnabledState.Add(Manifest.ModId, true);
				}
			}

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

			// Parse voicebanks array if present (Paket E)
			const TArray<TSharedPtr<FJsonValue>>* VoicebanksArray;
			if (ManifestObj->TryGetArrayField(TEXT("voicebanks"), VoicebanksArray))
			{
				for (const TSharedPtr<FJsonValue>& VoicebankValue : *VoicebanksArray)
				{
					const TSharedPtr<FJsonObject>* VoicebankObj;
					if (VoicebankValue->TryGetObject(VoicebankObj))
					{
						ParseVoicebankManifest(*VoicebankObj, ModDir, Manifest.ModId);
					}
				}
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("Mod manifest JSON invalid: %s"), *ManifestPath);
		}
	}
}

void UWormModManagerSubsystem::MountPakFiles()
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
		TArray<FString> PakFiles;
		FPlatformFileManager::Get().GetPlatformFile().FindFiles(PakFiles, *ModDir, TEXT("pak"));

		for (const FString& PakFile : PakFiles)
		{
			const FString PakFilePath = FPaths::Combine(ModDir, PakFile);

			FPakPlatformFile* PakPlatformFile = new FPakPlatformFile();
			IPlatformFile* InnerPlatformFile = &FPlatformFileManager::Get().GetPlatformFile();
			if (!PakPlatformFile->Initialize(InnerPlatformFile, TEXT("")))
			{
				delete PakPlatformFile;
				UE_LOG(LogTemp, Error, TEXT("Failed to initialize Pak platform file: %s"), *PakFilePath);
				continue;
			}

			if (PakPlatformFile->Mount(*PakFilePath, 0, *ModDir))
			{
				const bool bInserted = FPlatformFileManager::Get().InsertPlatformFile(PakPlatformFile);
				if (!bInserted)
				{
					// Insert fehlgeschlagen: Mount ruegaengig machen, sonst leakt die Instanz.
					PakPlatformFile->Unmount(*PakFilePath);
					delete PakPlatformFile;
					UE_LOG(LogTemp, Error, TEXT("Failed to insert Pak platform file: %s"), *PakFilePath);
					continue;
				}

				MountedPakFiles.Add(PakPlatformFile);
				UE_LOG(LogTemp, Log, TEXT("Mounted Pak File: %s"), *PakFilePath);
			}
			else
			{
				delete PakPlatformFile;
				UE_LOG(LogTemp, Error, TEXT("Failed to mount Pak file: %s"), *PakFilePath);
			}
		}
	}
}

void UWormModManagerSubsystem::UnmountPakFiles()
{
	if (MountedPakFiles.IsEmpty())
	{
		return;
	}

	const int32 RemovedCount = MountedPakFiles.Num();

	for (FPakPlatformFile* PakPlatformFile : MountedPakFiles)
	{
		if (!PakPlatformFile)
		{
			continue;
		}

		// Instanz aus dem PlatformFileManager entfernen, BEVOR sie stirbt.
		// Bleibt die FPakPlatformFile-Instanz im Manager haengen, assertiert die Engine
		// beim Shutdown ("FoundElement == PlatformFileToRemove" in PlatformFileManager.cpp),
		// weil sie dann waehrend/ohne korrekten Removal-Pfad geleert wird.
		FPlatformFileManager::Get().RemovePlatformFile(PakPlatformFile);

		delete PakPlatformFile;
	}

	MountedPakFiles.Empty();
	UE_LOG(LogTemp, Log, TEXT("UnmountPakFiles: %d Mod-Paks entfernt"), RemovedCount);
}

FString UWormModManagerSubsystem::ComputeModContentHash(const FString& ModDir)
{
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();

	TArray<FString> AllFiles;
	PlatformFile.IterateDirectoryRecursively(*ModDir,
		[&AllFiles, &ModDir](const TCHAR* FilenameOrDirectory, bool bIsDirectory)
		{
			if (!bIsDirectory)
			{
				FString FullPath(FilenameOrDirectory);
				// Store relative path for deterministic ordering
				FullPath.RightChopInline(ModDir.Len() + 1, EAllowShrinking::No);
				AllFiles.Add(FullPath);
			}
			return true;
		});

	AllFiles.Sort();

	// Concatenate all file contents with relative path prefixes for deterministic hashing.
	FString HashInput;
	for (const FString& RelPath : AllFiles)
	{
		const FString FullPath = FPaths::Combine(ModDir, RelPath);
		FString FileContent;
		if (FFileHelper::LoadFileToString(FileContent, *FullPath))
		{
			HashInput += RelPath + TEXT(":") + FileContent;
		}
	}

	if (HashInput.IsEmpty())
	{
		return FString();
	}

	// Use FSHA1 to hash the concatenated content.
	const FTCHARToUTF8 Utf8Converter(*HashInput);
	FSHAHash Result = FSHA1::HashBuffer(Utf8Converter.Get(), Utf8Converter.Length());
	return Result.ToString();
}

TArray<FString> UWormModManagerSubsystem::CheckModChecksums(const TMap<FString, FString>& ServerModHashes) const
{
	TArray<FString> Mismatches;

	for (const auto& Pair : ServerModHashes)
	{
		const FString* LocalHash = LocalModChecksums.Find(Pair.Key);
		if (!LocalHash || *LocalHash != Pair.Value)
		{
			Mismatches.Add(Pair.Key);
		}
	}

	return Mismatches;
}