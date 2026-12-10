#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "StructUtils/InstancedStruct.h"
#include "WormPayloadEffect.h"
#include "WormWeaponDefinition.generated.h"

class UWormPayloadRegistry;

UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormWeaponDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	TSubclassOf<AActor> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics")
	float WindInfluence = 1.0f;

	// --- P5.2: Taktik-Mechaniken ---

	/** Maximale Schussanzahl pro Waffe; -1 = unendlich. Wird pro Wurm zurueckgesetzt, wenn die Waffe neu eingesammelt/gewaehlt wird. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Tactics")
	int32 AmmoCount = -1;

	/** Optionales Override fuer die Retreat-Zeit dieser Waffe (Sekunden); <= 0 = Scheme-RetreatTimeSeconds nutzen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Tactics")
	float RetreatTimeOverride = 0.0f;

	/** Cooldown in Sekunden nach dem Schuss (Echtzeit-Modus); wird mit Scheme->WeaponCooldownMultiplier multipliziert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Tactics")
	float CooldownSeconds = 0.0f;

	// --- P3.1: Meta-Progression Unlocks & Perks ---

	/** Freischalt-Kosten in Währung (0 = sofort verfügbar). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Progression")
	int32 UnlockCost = 0;

	/** Mindest-Rang für Freischaltung (Progression-Modus). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Progression")
	int32 RequiredRank = 1;

	/** Erhöht Cluster-Splitter-Anzahl um diesen Wert (Waffen-Perk). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Progression")
	float ClusterSplitterBonus = 1.0f;

	/** Erhöht Krater-Radius um diesen Multiplikator (Waffen-Perk). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Progression")
	float CraterRadiusBonus = 1.0f;

	/** Erhöht Seilwinch-Geschwindigkeit um diesen Multiplikator (Waffen-Perk). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon|Progression")
	float RopeWinchSpeedBonus = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Payloads")
	TArray<FInstancedStruct> OnDetonatePayloads;

	/**
	 * Name eines Payload-Builder-Eintrags in UWormPayloadRegistry (z. B. "Crater").
	 * FInstancedStruct-Payloads lassen sich in .uassets/Python nicht serialisieren;
	 * der Name wird stattdessen zur Laufzeit im Registry-Builder aufgelöst.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Payloads")
	FString DefaultPayloadName;

	/**
	 * Baut DefaultPayloadName ueber die Registry in OnDetonatePayloads (idempotent:
	 * ueberspringt, wenn bereits Payloads vorhanden sind oder der Name leer/unbekannt ist).
	 */
	void EnsureDefaultPayload(UWormPayloadRegistry& Registry);
};