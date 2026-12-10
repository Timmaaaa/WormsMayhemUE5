#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "WormProgressionSubsystem.generated.h"

class UWormPerkAsset;
class UWormCosmeticAsset;
class UWormWeaponDefinition;

/**
 * Verwaltet Meta-Progression: XP, Rang, Währung, freigeschaltete Perks & Cosmetics.
 * Läuft als GameInstance-Subsystem (persistent über Maps hinweg).
 */
UCLASS()
class WORMSCORE_API UWormProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** XP-Verdienst (aus Matches, Stil-Kills, Herausforderungen). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void AddXP(int32 Amount);

	/** Währung verdienen (Scrap / Gold-Nuts). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void AddCurrency(int32 Amount);

	/** Rang berechnen (basierend auf XP). */
	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetRank() const;

	/** Aktueller Rang-Name. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	FString GetRankName() const;

	/** XP für nächsten Rang. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetXPForNextRank() const;

	/** Aktueller Währungsbetrag. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetCurrency() const;

	/** Aktuelles XP. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	int32 GetXP() const;

	/** Perk freischalten (kostet Währung). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	bool UnlockPerk(UWormPerkAsset* Perk);

	/** Ist Perk freigeschaltet? */
	UFUNCTION(BlueprintPure, Category = "Progression")
	bool IsPerkUnlocked(const FString& PerkId) const;

	/** Alle freigeschalteten Perks. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	TArray<UWormPerkAsset*> GetUnlockedPerks() const;

	/** Cosmetic freischalten (kostet Währung). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	bool UnlockCosmetic(UWormCosmeticAsset* Cosmetic);

	/** Ist Cosmetic freigeschaltet? */
	UFUNCTION(BlueprintPure, Category = "Progression")
	bool IsCosmeticUnlocked(const FString& CosmeticId) const;

	/** Alle freigeschalteten Cosmetics. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	TArray<UWormCosmeticAsset*> GetUnlockedCosmetics() const;

	/** Perk ausrüsten (nur freigeschaltete Perks). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	bool EquipPerk(UWormPerkAsset* Perk);

	/** Cosmetic ausrüsten (nur freigeschaltete Cosmetics). */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	bool EquipCosmetic(UWormCosmeticAsset* Cosmetic);

	/** Ausgerüsteter Perk. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	UWormPerkAsset* GetEquippedPerk() const;

	/** Ausgerüstetes Cosmetic. */
	UFUNCTION(BlueprintPure, Category = "Progression")
	UWormCosmeticAsset* GetEquippedCosmetic() const;

	/** Fortschritt speichern. */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void SaveProgression();

	/** Fortschritt laden. */
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void LoadProgression();

	// --- P3.1: Weapon Unlocks ---

	/** Waffe freischalten (kostet Währung). */
	UFUNCTION(BlueprintCallable, Category = "Progression|Weapons")
	bool UnlockWeapon(UWormWeaponDefinition* Weapon);

	/** Ist Waffe freigeschaltet? */
	UFUNCTION(BlueprintPure, Category = "Progression|Weapons")
	bool IsWeaponUnlocked(UWormWeaponDefinition* Weapon) const;

	/** Alle freigeschalteten Waffen. */
	UFUNCTION(BlueprintPure, Category = "Progression|Weapons")
	TArray<UWormWeaponDefinition*> GetUnlockedWeapons() const;

private:
	/** Aktueller XP. */
	int32 XP = 0;

	/** Aktuelle Währung. */
	int32 Currency = 0;

	/** Freigeschaltete Perks (IDs). */
	TArray<FString> UnlockedPerkIds;

	/** Freigeschaltete Cosmetics (IDs). */
	TArray<FString> UnlockedCosmeticIds;

	/** Freigeschaltete Waffen (IDs; P3.1). */
	TArray<FString> UnlockedWeaponIds;

	/** Ausgerüsteter Perk. */
	TObjectPtr<UWormPerkAsset> EquippedPerk = nullptr;

	/** Ausgerüstetes Cosmetic. */
	TObjectPtr<UWormCosmeticAsset> EquippedCosmetic = nullptr;

	/** Rang-Schwellen (XP-basiert). */
	static constexpr int32 RankThresholds[] = { 0, 100, 300, 600, 1000, 1500, 2100, 2800, 3600, 4500, 5500 };
	static constexpr int32 NumRanks = 11;
};