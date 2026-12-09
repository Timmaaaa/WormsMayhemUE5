#include "Settings/WormSettingsSubsystem.h"
#include "Movement/WormCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"

void UWormSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettings();
}

void UWormSettingsSubsystem::Deinitialize()
{
	RegisteredCharacters.Empty();
	CachedSettings = nullptr;
	Super::Deinitialize();
}

void UWormSettingsSubsystem::LoadSettings()
{
	if (CachedSettings)
	{
		return;
	}

	if (UGameplayStatics::DoesSaveGameExist(GetSlotName(), GetSlotVersion()))
	{
		CachedSettings = Cast<UWormSaveGame>(UGameplayStatics::LoadGameFromSlot(GetSlotName(), GetSlotVersion()));
	}

	if (!CachedSettings)
	{
		CachedSettings = Cast<UWormSaveGame>(UGameplayStatics::CreateSaveGameObject(UWormSaveGame::StaticClass()));
	}

	ApplyAll();
}

void UWormSettingsSubsystem::SaveSettings()
{
	if (!CachedSettings)
	{
		return;
	}

	UGameplayStatics::SaveGameToSlot(CachedSettings, GetSlotName(), GetSlotVersion());
}

void UWormSettingsSubsystem::ApplyGraphicsPreset(int32 PresetIndex)
{
	PresetIndex = FMath::Clamp(PresetIndex, 0, 3);
	if (CachedSettings)
	{
		CachedSettings->GraphicsPresetIndex = PresetIndex;
	}

	if (UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		switch (PresetIndex)
		{
		case 0: // Low
			UserSettings->SetOverallScalabilityLevel(0);
			UserSettings->SetShadowQuality(0);
			UserSettings->SetViewDistanceQuality(0);
			break;
		case 1: // Medium
			UserSettings->SetOverallScalabilityLevel(1);
			UserSettings->SetShadowQuality(1);
			UserSettings->SetViewDistanceQuality(1);
			break;
		case 2: // High
			UserSettings->SetOverallScalabilityLevel(2);
			UserSettings->SetShadowQuality(2);
			UserSettings->SetViewDistanceQuality(2);
			break;
		case 3: // 8GB-VRAM-Safe: Hohe Bildqualitaet, limited View Distance / Shadows.
			UserSettings->SetOverallScalabilityLevel(2);
			UserSettings->SetShadowQuality(1);
			UserSettings->SetViewDistanceQuality(1);
			break;
		}
		UserSettings->ApplyNonResolutionSettings();
		UserSettings->SaveConfig();
	}

	// Preset-default fuer Voxel-Sichtweite (User kann danach ueberschreiben).
	const int32 PresetViewDistance[] = { 3, 5, 8, 4 };
	if (CachedSettings)
	{
		CachedSettings->VoxelViewDistanceChunks = PresetViewDistance[PresetIndex];
	}
}

void UWormSettingsSubsystem::SetAudioVolumes(float InMaster, float InSfx, float InMusic, float InVoicebank)
{
	if (!CachedSettings)
	{
		return;
	}

	CachedSettings->MasterVolume = FMath::Clamp(InMaster, 0.0f, 1.0f);
	CachedSettings->SfxVolume = FMath::Clamp(InSfx, 0.0f, 1.0f);
	CachedSettings->MusicVolume = FMath::Clamp(InMusic, 0.0f, 1.0f);
	CachedSettings->VoicebankVolume = FMath::Clamp(InVoicebank, 0.0f, 1.0f);

	ApplyAll();
}

void UWormSettingsSubsystem::SetGameplayInput(float InSensitivity, bool bInInvertY)
{
	if (!CachedSettings)
	{
		return;
	}

	CachedSettings->CameraSensitivity = FMath::Clamp(InSensitivity, 0.1f, 5.0f);
	CachedSettings->bInvertYAxis = bInInvertY;
	PushGameplayInputToCharacters();
}

void UWormSettingsSubsystem::RegisterCharacter(AWormCharacter* Worm)
{
	if (!Worm)
	{
		return;
	}

	RegisteredCharacters.Add(Worm);
	Worm->SetLookSensitivityForTest(GetCameraSensitivity(), GetInvertY());
}

void UWormSettingsSubsystem::UnregisterCharacter(AWormCharacter* Worm)
{
	RegisteredCharacters.RemoveAllSwap([Worm](const TWeakObjectPtr<AWormCharacter>& Ptr)
	{
		return !Ptr.IsValid() || Ptr.Get() == Worm;
	});
}

void UWormSettingsSubsystem::PushGameplayInputToCharacters()
{
	for (auto It = RegisteredCharacters.CreateIterator(); It; ++It)
	{
		if (AWormCharacter* Worm = It->Get())
		{
			Worm->SetLookSensitivityForTest(GetCameraSensitivity(), GetInvertY());
		}
		else
		{
			It.RemoveCurrent();
		}
	}
}

void UWormSettingsSubsystem::ApplyAll()
{
	if (!CachedSettings)
	{
		return;
	}

	ApplyGraphicsPreset(CachedSettings->GraphicsPresetIndex);
}