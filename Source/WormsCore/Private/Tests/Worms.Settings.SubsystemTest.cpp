#include "Misc/AutomationTest.h"
#include "Settings/WormSettingsSubsystem.h"
#include "Settings/WormSaveGame.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsSettingsSubsystemTest,
	"Worms.Settings.Subsystem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsSettingsSubsystemTest::RunTest(const FString& Parameters)
{
	// Eigene Instanz (NullRHI hat keinen GameViewport/GameEngine).
	// Outer = frischer GameInstance (ClassWithin-Ensure erfuellt).
	UGameInstance* TestGameInstance = NewObject<UGameInstance>();
	UWormSettingsSubsystem* Settings = NewObject<UWormSettingsSubsystem>(TestGameInstance);
	TestNotNull(TEXT("Subsystem instanziiert"), Settings);
	if (!Settings)
	{
		return false;
	}

	Settings->LoadSettings();

	UWormSaveGame* Save = Settings->GetSaveGame();
	TestNotNull(TEXT("SaveGame nach Initialize geladen"), Save);

	// Preset anwenden + clamping.
	Settings->ApplyGraphicsPreset(2);
	TestEqual(TEXT("Preset 2 gespeichert"), Save->GraphicsPresetIndex, 2);
	TestEqual(TEXT("Preset 2 Voxel-Sichtweite"), Save->VoxelViewDistanceChunks, 8);

	Settings->ApplyGraphicsPreset(99);
	TestEqual(TEXT("Preset-Index geclampt"), Save->GraphicsPresetIndex, 3);

	// Audio-Clamping.
	Settings->SetAudioVolumes(5.0f, -1.0f, 0.5f, 1.0f);
	TestEqual(TEXT("Master geclampt"), Save->MasterVolume, 1.0f);
	TestEqual(TEXT("SFX geclampt"), Save->SfxVolume, 0.0f);
	TestEqual(TEXT("Musik uebernommen"), Save->MusicVolume, 0.5f);

	// Gameplay-Input.
	Settings->SetGameplayInput(10.0f, true);
	TestEqual(TEXT("Sensitivity geclampt"), Save->CameraSensitivity, 5.0f);
	TestEqual(TEXT("InvertY uebernommen"), Save->bInvertYAxis, true);
	TestEqual(TEXT("Getter Sensitivity"), Settings->GetCameraSensitivity(), 5.0f);
	TestEqual(TEXT("Getter InvertY"), Settings->GetInvertY(), true);

	// Slot-Name stabil.
	TestEqual(TEXT("Slot-Name"), UWormSettingsSubsystem::GetSlotName(), FString(TEXT("WormsMayhemSettings")));

	return true;
}

#endif