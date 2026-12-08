#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWave.h"
#include "WormVoicebank.generated.h"

/** Ein geladener Sound-Slot einer Community-Voicebank (Event-Tag -> Runtime-SoundWave). */
USTRUCT(BlueprintType)
struct WORMSMODSDK_API FWormVoicebankEntry
{
	GENERATED_BODY()

	/** Event-Schluessel, z. B. "Fire", "Hurt", "Victory", "TurnStart", "Retreat", "Jump". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString EventTag;

	/** Pfad relativ zum Mod-Verzeichnis, z. B. "Audio/Fire.wav". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString RelativeFilePath;

	/** Zur Laufzeit erzeugter PCM-SoundWave (aus WAV-Bytes); nullptr bei Ladefehler. */
	UPROPERTY(Transient)
	TObjectPtr<USoundWave> SoundWave;
};

/** Eine aus mod.json geladene Voicebank (voicebanks[]-Manifest). */
USTRUCT(BlueprintType)
struct WORMSMODSDK_API FWormVoicebankManifest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString VoicebankId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ModId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FWormVoicebankEntry> Entries;

	/** Slot zu einem Event-Tag suchen; nullptr wenn nicht vorhanden. */
	const FWormVoicebankEntry* FindEntry(const FString& EventTag) const
	{
		return Entries.FindByPredicate([&EventTag](const FWormVoicebankEntry& Entry)
		{
			return Entry.EventTag.Equals(EventTag, ESearchCase::IgnoreCase);
		});
	}
};