#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "WormModManagerSubsystem.h"
#include "WormVoicebank.h"
#include "Sound/SoundWave.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

#if !UE_BUILD_SHIPPING

namespace
{
	/** Erzeugt eine minimale 16-bit-PCM-WAV-Datei (Mono, 44.1kHz, 0.1s). */
	bool WriteTestWav(const FString& Path)
	{
		const uint32 SampleRate = 44100;
		const uint16 NumChannels = 1;
		const uint16 BitsPerSample = 16;
		const uint32 NumFrames = SampleRate / 10; // 0.1 s
		const uint32 BlockAlign = NumChannels * (BitsPerSample / 8);
		const uint32 DataSize = NumFrames * BlockAlign;

		TArray<uint8> Wav;
		Wav.Add(0x52); Wav.Add(0x49); Wav.Add(0x46); Wav.Add(0x46); // RIFF
		const uint32 RiffSize = 36 + DataSize;
		Wav.Append(reinterpret_cast<const uint8*>(&RiffSize), 4);
		Wav.Add(0x57); Wav.Add(0x41); Wav.Add(0x56); Wav.Add(0x45); // WAVE

		Wav.Add(0x66); Wav.Add(0x6D); Wav.Add(0x74); Wav.Add(0x20); // fmt_
		const uint32 FmtSize = 16;
		Wav.Append(reinterpret_cast<const uint8*>(&FmtSize), 4);
		const uint16 AudioFormat = 1; // PCM
		Wav.Append(reinterpret_cast<const uint8*>(&AudioFormat), 2);
		Wav.Append(reinterpret_cast<const uint8*>(&NumChannels), 2);
		Wav.Append(reinterpret_cast<const uint8*>(&SampleRate), 4);
		const uint32 ByteRate = SampleRate * BlockAlign;
		Wav.Append(reinterpret_cast<const uint8*>(&ByteRate), 4);
		Wav.Append(reinterpret_cast<const uint8*>(&BlockAlign), 2);
		Wav.Append(reinterpret_cast<const uint8*>(&BitsPerSample), 2);

		Wav.Add(0x64); Wav.Add(0x61); Wav.Add(0x74); Wav.Add(0x61); // data
		Wav.Append(reinterpret_cast<const uint8*>(&DataSize), 4);
		Wav.SetNumZeroed(Wav.Num() + DataSize); // stummer PCM-Body

		return FFileHelper::SaveArrayToFile(Wav, *Path);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormModVoicebankTest,
	"Worms.Mods.Voicebank.LoadsWavAndHandlesMissingFiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormModVoicebankTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	UGameInstance* TestGameInstance = NewObject<UGameInstance>(TestWorld);
	TestGameInstance->Init();

	UWormModManagerSubsystem* ModManager = TestGameInstance->GetSubsystem<UWormModManagerSubsystem>();
	if (!TestTrue(TEXT("Mod-Manager-Subsystem verfügbar"), ModManager != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Test-WAV in den Mod-Ordner schreiben (wird vom Voicebank-Loader erwartet).
	const FString ModAudioDir = FPaths::ProjectDir() / TEXT("Mods/ExampleCommunityMod/Audio");
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.CreateDirectoryTree(*ModAudioDir))
	{
		AddWarning(FString::Printf(TEXT("Audio-Ordner konnte nicht erzeugt werden: %s"), *ModAudioDir));
	}

	const FString TestWavPath = FPaths::Combine(ModAudioDir, TEXT("Fire.wav"));
	if (!TestTrue(TEXT("Test-WAV geschrieben"), WriteTestWav(TestWavPath)))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Mods neu laden: voicebanks[]-Manifest wird geparst, Fire.wav als SoundWave erzeugt.
	ModManager->LoadMods();

	const FWormVoicebankManifest* Voicebank = ModManager->GetVoicebank(TEXT("voicebank.community_heavy"));
	TestNotNull(TEXT("Voicebank voicebank.community_heavy registriert"), Voicebank);
	if (!Voicebank)
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	TestTrue(TEXT("Mindestens ein Voicebank-Slot geladen"), Voicebank->Entries.Num() > 0);

	// Fire-Slot: vorhandene WAV-Datei -> SoundWave erzeugt.
	const FWormVoicebankEntry* FireEntry = Voicebank->FindEntry(TEXT("Fire"));
	TestNotNull(TEXT("Fire-Slot im Manifest"), FireEntry);
	if (FireEntry)
	{
		TestTrue(TEXT("Fire-SoundWave aus WAV geladen"), FireEntry->SoundWave != nullptr);
		if (FireEntry->SoundWave)
		{
			// USoundWave::GetSampleRate() ist in 5.8 protected; der SampleRate wird
			// über das öffentliche ImportedSampleRate-Interface geprüft.
			TestEqual(TEXT("ImportedSampleRate = 44100"), FireEntry->SoundWave->GetImportedSampleRate(), 44100u);
			// Duration ist private in USoundWave (UE 5.8) ohne öffentlichen Setter.
			// Für procedural waves ist GetNumFrames() der zuverläßliche Proxy:
			// 44100 Hz * 0.1 s = 4410 Frames (Toleranz ±100).
			const int32 ExpectedFrames = 4410;
			TestTrue(TEXT("NumFrames ~ 4410 (0.1s bei 44100Hz)"),
				FMath::Abs(static_cast<int32>(FireEntry->SoundWave->GetNumFrames()) - ExpectedFrames) <= 100);
		}
	}

	// Fehlende Datei: Manifest-Slot existiert, SoundWave bleibt nullptr (graceful Fallback).
	const FWormVoicebankEntry* MissingEntry = Voicebank->FindEntry(TEXT("MissingAudioTest"));
	TestNotNull(TEXT("MissingAudioTest-Slot im Manifest"), MissingEntry);
	if (MissingEntry)
	{
		TestTrue(TEXT("Fehlende Audiodatei -> nullptr SoundWave (kein Crash)"), MissingEntry->SoundWave == nullptr);
	}

	// PlayVoiceEvent: fehlendes Event -> false, kein Crash; vorhandenes Event -> true.
	TestFalse(TEXT("Unbekanntes Event -> PlayVoiceEvent false"),
		ModManager->PlayVoiceEvent(TEXT("voicebank.community_heavy"), TEXT("DoesNotExist"), TestWorld, FVector::ZeroVector));
	TestTrue(TEXT("Fire-Event mit SoundWave -> PlayVoiceEvent true"),
		ModManager->PlayVoiceEvent(TEXT("voicebank.community_heavy"), TEXT("Fire"), TestWorld, FVector::ZeroVector));
	TestFalse(TEXT("Unbekannte Voicebank -> PlayVoiceEvent false"),
		ModManager->PlayVoiceEvent(TEXT("voicebank.gibt_nicht"), TEXT("Fire"), TestWorld, FVector::ZeroVector));

	// IDs-Listing konsistent.
	TestTrue(TEXT("GetAllVoicebankIds enthält voicebank.community_heavy"),
		ModManager->GetAllVoicebankIds().Contains(TEXT("voicebank.community_heavy")));

	// Test-WAV wieder entfernen (Mod-Ordner bleibt sauber).
	PlatformFile.DeleteFile(*TestWavPath);

	TestGameInstance->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING