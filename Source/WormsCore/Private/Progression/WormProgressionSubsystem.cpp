#include "Progression/WormProgressionSubsystem.h"
#include "Progression/WormPerkAsset.h"
#include "Progression/WormCosmeticAsset.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Settings/WormSaveGame.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UWormProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadProgression();
}

void UWormProgressionSubsystem::Deinitialize()
{
	SaveProgression();
	Super::Deinitialize();
}

void UWormProgressionSubsystem::AddXP(int32 Amount)
{
	XP += Amount;
	UE_LOG(LogTemp, Log, TEXT("Progression: +%d XP (Gesamt: %d)"), Amount, XP);
}

void UWormProgressionSubsystem::AddCurrency(int32 Amount)
{
	Currency += Amount;
	UE_LOG(LogTemp, Log, TEXT("Progression: +%d Währung (Gesamt: %d)"), Amount, Currency);
}

int32 UWormProgressionSubsystem::GetRank() const
{
	// Finde höchsten Rang, dessen Schwelle <= XP ist.
	int32 Rank = 0;
	for (int32 i = 0; i < NumRanks; ++i)
	{
		if (XP >= RankThresholds[i])
		{
			Rank = i;
		}
	}
	return Rank;
}

FString UWormProgressionSubsystem::GetRankName() const
{
	const int32 Rank = GetRank();
	switch (Rank)
	{
	case 0: return TEXT("Recruit");
	case 1: return TEXT("Private");
	case 2: return TEXT("Corporal");
	case 3: return TEXT("Sergeant");
	case 4: return TEXT("Lieutenant");
	case 5: return TEXT("Captain");
	case 6: return TEXT("Major");
	case 7: return TEXT("Colonel");
	case 8: return TEXT("Brigadier");
	case 9: return TEXT("General");
	case 10: return TEXT("Worm Lord");
	default: return TEXT("Unknown");
	}
}

int32 UWormProgressionSubsystem::GetXPForNextRank() const
{
	const int32 Rank = GetRank();
	if (Rank >= NumRanks - 1)
	{
		return 0; // Max-Rang erreicht.
	}
	return RankThresholds[Rank + 1] - XP;
}

int32 UWormProgressionSubsystem::GetCurrency() const
{
	return Currency;
}

int32 UWormProgressionSubsystem::GetXP() const
{
	return XP;
}

bool UWormProgressionSubsystem::UnlockPerk(UWormPerkAsset* Perk)
{
	if (!Perk || IsPerkUnlocked(Perk->PerkId))
	{
		return false;
	}

	if (Currency < Perk->UnlockCost)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Nicht genug Währung für Perk '%s' (%d/%d)"),
			*Perk->DisplayName, Currency, Perk->UnlockCost);
		return false;
	}

	if (GetRank() < Perk->RequiredRank)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Rang zu niedrig für Perk '%s' (Rang %d/%d)"),
			*Perk->DisplayName, GetRank(), Perk->RequiredRank);
		return false;
	}

	Currency -= Perk->UnlockCost;
	UnlockedPerkIds.Add(Perk->PerkId);
	SaveProgression();

	UE_LOG(LogTemp, Log, TEXT("Progression: Perk '%s' freigeschaltet (Kosten: %d)"),
		*Perk->DisplayName, Perk->UnlockCost);
	return true;
}

bool UWormProgressionSubsystem::IsPerkUnlocked(const FString& PerkId) const
{
	return UnlockedPerkIds.Contains(PerkId);
}

TArray<UWormPerkAsset*> UWormProgressionSubsystem::GetUnlockedPerks() const
{
	TArray<UWormPerkAsset*> Result;
	// In einer echten Implementierung würden hier die Perks aus dem Asset-Registry geladen.
	// Für jetzt: leeres Array (Perks werden über Editor-DAs verwaltet).
	return Result;
}

bool UWormProgressionSubsystem::UnlockCosmetic(UWormCosmeticAsset* Cosmetic)
{
	if (!Cosmetic || IsCosmeticUnlocked(Cosmetic->CosmeticId))
	{
		return false;
	}

	if (Currency < Cosmetic->UnlockCost)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Nicht genug Währung für Cosmetic '%s' (%d/%d)"),
			*Cosmetic->DisplayName, Currency, Cosmetic->UnlockCost);
		return false;
	}

	if (GetRank() < Cosmetic->RequiredRank)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Rang zu niedrig für Cosmetic '%s' (Rang %d/%d)"),
			*Cosmetic->DisplayName, GetRank(), Cosmetic->RequiredRank);
		return false;
	}

	Currency -= Cosmetic->UnlockCost;
	UnlockedCosmeticIds.Add(Cosmetic->CosmeticId);
	SaveProgression();

	UE_LOG(LogTemp, Log, TEXT("Progression: Cosmetic '%s' freigeschaltet (Kosten: %d)"),
		*Cosmetic->DisplayName, Cosmetic->UnlockCost);
	return true;
}

bool UWormProgressionSubsystem::IsCosmeticUnlocked(const FString& CosmeticId) const
{
	return UnlockedCosmeticIds.Contains(CosmeticId);
}

TArray<UWormCosmeticAsset*> UWormProgressionSubsystem::GetUnlockedCosmetics() const
{
	TArray<UWormCosmeticAsset*> Result;
	// In einer echten Implementierung würden hier die Cosmetics aus dem Asset-Registry geladen.
	// Für jetzt: leeres Array (Cosmetics werden über Editor-DAs verwaltet).
	return Result;
}

bool UWormProgressionSubsystem::EquipPerk(UWormPerkAsset* Perk)
{
	if (!Perk || !IsPerkUnlocked(Perk->PerkId))
	{
		return false;
	}

	EquippedPerk = Perk;
	UE_LOG(LogTemp, Log, TEXT("Progression: Perk '%s' ausgerüstet"), *Perk->DisplayName);
	return true;
}

bool UWormProgressionSubsystem::EquipCosmetic(UWormCosmeticAsset* Cosmetic)
{
	if (!Cosmetic || !IsCosmeticUnlocked(Cosmetic->CosmeticId))
	{
		return false;
	}

	EquippedCosmetic = Cosmetic;
	UE_LOG(LogTemp, Log, TEXT("Progression: Cosmetic '%s' ausgerüstet"), *Cosmetic->DisplayName);
	return true;
}

UWormPerkAsset* UWormProgressionSubsystem::GetEquippedPerk() const
{
	return EquippedPerk;
}

UWormCosmeticAsset* UWormProgressionSubsystem::GetEquippedCosmetic() const
{
	return EquippedCosmetic;
}

// --- P3.1: Weapon Unlocks ---

bool UWormProgressionSubsystem::UnlockWeapon(UWormWeaponDefinition* Weapon)
{
	if (!Weapon)
	{
		return false;
	}

	const FString WeaponId = Weapon->GetName();
	if (UnlockedWeaponIds.Contains(WeaponId))
	{
		return false; // Bereits freigeschaltet.
	}

	if (Currency < Weapon->UnlockCost)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Nicht genug Währung für Waffe '%s' (%d/%d)"),
			*Weapon->GetName(), Currency, Weapon->UnlockCost);
		return false;
	}

	if (GetRank() < Weapon->RequiredRank)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: Rang zu niedrig für Waffe '%s' (Rang %d/%d)"),
			*Weapon->GetName(), GetRank(), Weapon->RequiredRank);
		return false;
	}

	Currency -= Weapon->UnlockCost;
	UnlockedWeaponIds.Add(WeaponId);
	SaveProgression();

	UE_LOG(LogTemp, Log, TEXT("Progression: Waffe '%s' freigeschaltet (Kosten: %d)"),
		*Weapon->GetName(), Weapon->UnlockCost);
	return true;
}

bool UWormProgressionSubsystem::IsWeaponUnlocked(UWormWeaponDefinition* Weapon) const
{
	if (!Weapon)
	{
		return false;
	}

	// UnlockCost == 0 → sofort verfügbar.
	if (Weapon->UnlockCost == 0)
	{
		return true;
	}

	return UnlockedWeaponIds.Contains(Weapon->GetName());
}

TArray<UWormWeaponDefinition*> UWormProgressionSubsystem::GetUnlockedWeapons() const
{
	TArray<UWormWeaponDefinition*> Result;
	// In einer echten Implementierung würden hier die Waffen aus dem Asset-Registry geladen.
	// Für jetzt: leeres Array (Waffen werden über Editor-DAs verwaltet).
	return Result;
}

// --- P4.2d: OpenWorld Progression & World State ---

void UWormProgressionSubsystem::MarkFortCaptured(const FString& FortName, EWormFortFaction Faction)
{
	if (CapturedFortNames.Contains(FortName))
	{
		return; // Bereits erobert.
	}

	CapturedFortNames.Add(FortName);

	// Boss-Blueprint pro Fraktion freischalten.
	FString BlueprintId;
	switch (Faction)
	{
	case EWormFortFaction::RostBrigade:
		BlueprintId = TEXT("BossBlueprint_RustBrigade");
		break;
	case EWormFortFaction::TiefseeKorsaren:
		BlueprintId = TEXT("BossBlueprint_AbyssCorsairs");
		break;
	case EWormFortFaction::ObsidianGarde:
		BlueprintId = TEXT("BossBlueprint_ObsidianGuard");
		break;
	}

	if (!BlueprintId.IsEmpty() && !UnlockedBossBlueprintIds.Contains(BlueprintId))
	{
		UnlockedBossBlueprintIds.Add(BlueprintId);
		UE_LOG(LogTemp, Log, TEXT("Progression: Boss-Blueprint '%s' freigeschaltet (Fort '%s')"), *BlueprintId, *FortName);
	}

	SaveProgression();
	UE_LOG(LogTemp, Log, TEXT("Progression: Fort '%s' als erobert markiert (%d/%d)"),
		*FortName, CapturedFortNames.Num(), 3);
}

bool UWormProgressionSubsystem::IsFortCaptured(const FString& FortName) const
{
	return CapturedFortNames.Contains(FortName);
}

TArray<FString> UWormProgressionSubsystem::GetCapturedFortNames() const
{
	return CapturedFortNames;
}

bool UWormProgressionSubsystem::AreAllFortsCaptured() const
{
	return CapturedFortNames.Num() >= 3;
}

void UWormProgressionSubsystem::UnlockBossBlueprint(const FString& BlueprintId)
{
	if (!UnlockedBossBlueprintIds.Contains(BlueprintId))
	{
		UnlockedBossBlueprintIds.Add(BlueprintId);
		SaveProgression();
		UE_LOG(LogTemp, Log, TEXT("Progression: Boss-Blueprint '%s' freigeschaltet"), *BlueprintId);
	}
}

bool UWormProgressionSubsystem::IsBossBlueprintUnlocked(const FString& BlueprintId) const
{
	return UnlockedBossBlueprintIds.Contains(BlueprintId);
}

void UWormProgressionSubsystem::SaveProgression()
{
	SaveProgressionWithWorld(GetWorld());
}

void UWormProgressionSubsystem::LoadProgression()
{
	LoadProgressionWithWorld(GetWorld());
}

void UWormProgressionSubsystem::SaveProgressionWithWorld(UWorld* InWorld)
{
	// P4.2e: Persistiere Meta-Progression + OpenWorld-World-State in UWormSaveGame.
	if (!InWorld)
	{
		UE_LOG(LogTemp, Warning, TEXT("Progression: SaveProgressionWithWorld() — keine Welt, überspringe SaveGame"));
		return;
	}

	const FString SlotName = TEXT("WormsMayhemProgression");
	const int32 UserIndex = 0;

	UWormSaveGame* SaveGame = Cast<UWormSaveGame>(
		UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));

	if (!SaveGame)
	{
		SaveGame = NewObject<UWormSaveGame>();
	}

	// Meta-Progression (P3.1).
	SaveGame->SavedXP = XP;
	SaveGame->SavedCurrency = Currency;
	SaveGame->SavedUnlockedPerkIds = UnlockedPerkIds;
	SaveGame->SavedUnlockedCosmeticIds = UnlockedCosmeticIds;
	SaveGame->SavedUnlockedWeaponIds = UnlockedWeaponIds;

	// OpenWorld World-State (P4.2d).
	SaveGame->SavedCapturedFortNames = CapturedFortNames;
	SaveGame->SavedUnlockedBossBlueprintIds = UnlockedBossBlueprintIds;

	const bool bSaved = UGameplayStatics::SaveGameToSlot(SaveGame, SlotName, UserIndex);
	UE_LOG(LogTemp, Log, TEXT("Progression: %s — XP: %d, Währung: %d, Perks: %d, Cosmetics: %d, Forts: %d, Blueprints: %d"),
		bSaved ? TEXT("gespeichert") : TEXT("FEHLGESCHLAGEN"),
		XP, Currency, UnlockedPerkIds.Num(), UnlockedCosmeticIds.Num(),
		CapturedFortNames.Num(), UnlockedBossBlueprintIds.Num());
}

void UWormProgressionSubsystem::LoadProgressionWithWorld(UWorld* InWorld)
{
	// P4.2e: Lade Meta-Progression + OpenWorld-World-State aus UWormSaveGame.
	if (!InWorld)
	{
		return; // Keine Welt — Defaults beibehalten.
	}

	const FString SlotName = TEXT("WormsMayhemProgression");
	const int32 UserIndex = 0;

	UWormSaveGame* SaveGame = Cast<UWormSaveGame>(
		UGameplayStatics::LoadGameFromSlot(SlotName, UserIndex));

	if (!SaveGame)
	{
		UE_LOG(LogTemp, Log, TEXT("Progression: Kein SaveGame-Slot '%s' gefunden — frischer Spielstand"), *SlotName);
		return;
	}

	XP = SaveGame->SavedXP;
	Currency = SaveGame->SavedCurrency;
	UnlockedPerkIds = SaveGame->SavedUnlockedPerkIds;
	UnlockedCosmeticIds = SaveGame->SavedUnlockedCosmeticIds;
	UnlockedWeaponIds = SaveGame->SavedUnlockedWeaponIds;

	CapturedFortNames = SaveGame->SavedCapturedFortNames;
	UnlockedBossBlueprintIds = SaveGame->SavedUnlockedBossBlueprintIds;

	UE_LOG(LogTemp, Log, TEXT("Progression: geladen — XP: %d, Währung: %d, Perks: %d, Cosmetics: %d, Forts: %d, Blueprints: %d"),
		XP, Currency, UnlockedPerkIds.Num(), UnlockedCosmeticIds.Num(),
		CapturedFortNames.Num(), UnlockedBossBlueprintIds.Num());
}