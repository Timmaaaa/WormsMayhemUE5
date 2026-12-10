#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WormPerkAsset.generated.h"

/**
 * Definiert ein Perk für Meta-Progression.
 * Perks ändern Wurm-Eigenschaften (z.B. Featherweight: 50% weniger Fallschaden).
 */
UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormPerkAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Eindeutige ID für Speichern/Laden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk")
	FString PerkId;

	/** Anzeigename. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk")
	FString DisplayName;

	/** Beschreibung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk", meta = (MultiLine = true))
	FString Description;

	/** Freischalt-Kosten in Währung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk")
	int32 UnlockCost = 100;

	/** Mindest-Rang für Freischaltung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk")
	int32 RequiredRank = 1;

	// --- Perk-Effekte ---

	/** Reduziert Fallschaden um diesen Prozentsatz (0.0-1.0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FallDamageReduction = 0.0f;

	/** Erhöht Feuer- & Explosionsschaden um diesen Prozentsatz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float FireExplosionDamageBonus = 0.0f;

	/** Erhöht Ninja-Seil-Reichweite um diesen Prozentsatz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RopeRangeBonus = 0.0f;

	/** Erhöht Max-HP um diesen Wert. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects")
	int32 MaxHPBonus = 0;

	/** Reduziert Knockback-Impuls um diesen Prozentsatz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float KnockbackReduction = 0.0f;

	/** Verlängert 3D-Zielparabel (Wind Whisperer). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Perk|Effects")
	float TrajectoryPreviewExtension = 0.0f;

	/** Für Asset-Registry-Referenzen: gibt PerkId zurück. */
	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("WormPerk"), FName(*PerkId));
	}
};