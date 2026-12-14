#include "Misc/AutomationTest.h"
#include "Settings/WormSaveGame.h"
#include "Settings/WormSettingsSubsystem.h"
#include "Kismet/GameplayStatics.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsSettingsSaveGameTest,
	"Worms.Settings.SaveGame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsSettingsSaveGameTest::RunTest(const FString& Parameters)
{
	const FString Slot = TEXT("WormsMayhemSettingsTest");
	const int32 Version = 1;

	// Slot muss vorab leer sein (Test-Isolation).
	if (UGameplayStatics::DoesSaveGameExist(Slot, Version))
	{
		UGameplayStatics::DeleteGameInSlot(Slot, Version);
	}
	TestTrue(TEXT("Slot vor Test leer"), !UGameplayStatics::DoesSaveGameExist(Slot, Version));

	// Erzeugen, aendern, speichern.
	UWormSaveGame* Save = Cast<UWormSaveGame>(UGameplayStatics::CreateSaveGameObject(UWormSaveGame::StaticClass()));
	TestNotNull(TEXT("SaveGame erzeugt"), Save);
	Save->GraphicsPresetIndex = 3;
	Save->MasterVolume = 0.5f;
	Save->CameraSensitivity = 2.5f;
	Save->bInvertYAxis = true;

	TestTrue(TEXT("SaveGameToSlot erfolgreich"), UGameplayStatics::SaveGameToSlot(Save, Slot, Version));
	TestTrue(TEXT("Slot existiert nach Save"), UGameplayStatics::DoesSaveGameExist(Slot, Version));

	// Laden und Werte pruefen.
	UWormSaveGame* Loaded = Cast<UWormSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, Version));
	TestNotNull(TEXT("SaveGame geladen"), Loaded);
	TestEqual(TEXT("Preset persistiert"), Loaded->GraphicsPresetIndex, 3);
	TestEqual(TEXT("MasterVolume persistiert"), Loaded->MasterVolume, 0.5f);
	TestEqual(TEXT("Sensitivity persistiert"), Loaded->CameraSensitivity, 2.5f);
	TestEqual(TEXT("InvertY persistiert"), Loaded->bInvertYAxis, true);

	// Defaults frischer SaveGame.
	UWormSaveGame* Fresh = Cast<UWormSaveGame>(UGameplayStatics::CreateSaveGameObject(UWormSaveGame::StaticClass()));
	TestEqual(TEXT("Default-Preset Medium"), Fresh->GraphicsPresetIndex, 1);
	TestEqual(TEXT("Default-Sensitivity"), Fresh->CameraSensitivity, 1.0f);

	UGameplayStatics::DeleteGameInSlot(Slot, Version);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsSettingsSaveGameMigrationTest,
	"Worms.Settings.SaveGameMigration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormsSettingsSaveGameMigrationTest::RunTest(const FString& Parameters)
{
	// Simuliere altes SaveGame (Version 0 = vor Versionierung).
	UWormSaveGame* OldSave = Cast<UWormSaveGame>(UGameplayStatics::CreateSaveGameObject(UWormSaveGame::StaticClass()));
	TestNotNull(TEXT("Altes SaveGame erzeugt"), OldSave);
	OldSave->SaveGameVersion = 0; // Pre-versioning
	OldSave->GraphicsPresetIndex = 2;
	OldSave->MasterVolume = 0.8f;

	// Speichere in Slot Version 1 (altes Format).
	const FString Slot = TEXT("WormsMayhemSettingsMigrationTest");
	const int32 OldVersion = 1;
	if (UGameplayStatics::DoesSaveGameExist(Slot, OldVersion))
	{
		UGameplayStatics::DeleteGameInSlot(Slot, OldVersion);
	}
	TestTrue(TEXT("Altes SaveGame gespeichert"), UGameplayStatics::SaveGameToSlot(OldSave, Slot, OldVersion));

	// Lade und migriere.
	UWormSaveGame* Loaded = Cast<UWormSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, OldVersion));
	TestNotNull(TEXT("SaveGame geladen"), Loaded);
	TestEqual(TEXT("Version vor Migration: 0"), Loaded->SaveGameVersion, 0);

	TObjectPtr<UWormSaveGame> LoadedPtr = Loaded;
	UWormSettingsSubsystem::MigrateSaveGame(LoadedPtr);

	TestEqual(TEXT("Version nach Migration: current"), LoadedPtr->SaveGameVersion, WORMSAVEGAME_CURRENT_VERSION);
	TestEqual(TEXT("Preset erhalten nach Migration"), LoadedPtr->GraphicsPresetIndex, 2);
	TestEqual(TEXT("Volume erhalten nach Migration"), LoadedPtr->MasterVolume, 0.8f);

	UGameplayStatics::DeleteGameInSlot(Slot, OldVersion);
	return true;
}

#endif