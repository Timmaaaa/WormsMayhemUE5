#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WormCosmeticAsset.generated.h"

/** Cosmetic-Typen. */
UENUM(BlueprintType)
enum class EWormCosmeticType : uint8
{
	Hat UMETA(DisplayName = "Hat"),
	Gravestone UMETA(DisplayName = "Gravestone"),
	Voicebank UMETA(DisplayName = "Voicebank"),
	WeaponSkin UMETA(DisplayName = "Weapon Skin"),
	TeamBanner UMETA(DisplayName = "Team Banner"),
	VictoryAnimation UMETA(DisplayName = "Victory Animation")
};

/**
 * Definiert ein Cosmetic-Item für Individualisierung.
 * Cosmetics: Hats, Grabsteine, Voicebanks, Waffen-Skins, Team-Banner, Sieg-Animationen.
 */
UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormCosmeticAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Eindeutige ID für Speichern/Laden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FString CosmeticId;

	/** Anzeigename. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FString DisplayName;

	/** Beschreibung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic", meta = (MultiLine = true))
	FString Description;

	/** Freischalt-Kosten in Währung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	int32 UnlockCost = 50;

	/** Mindest-Rang für Freischaltung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	int32 RequiredRank = 1;

	/** Cosmetic-Typ. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	EWormCosmeticType CosmeticType = EWormCosmeticType::Hat;

	/** 3D-Mesh für Hat/Grabstein (StaticMesh). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Mesh")
	TObjectPtr<UStaticMesh> CosmeticMesh = nullptr;

	/** Voicebank-Datei (für Voicebank-Cosmetics). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic|Audio")
	FString VoicebankPath;

	/** Für Asset-Registry-Referenzen: gibt CosmeticId zurück. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("WormCosmetic"), FName(*CosmeticId));
	}
};