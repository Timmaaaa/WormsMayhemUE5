#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WormInputConfig.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * Input-Konfiguration (Paket C): sammelt die drei Mapping-Kontexte
 * (Default, Aim, Ninja-Seil) plus alle Gameplay-Input-Actions.
 * Die Kontexte werden pro possessing PlayerController in PossessedBy/UnPossessed
 * geaddet/entfernt (Hot-Seat); die Actions werden in SetupPlayerInputComponent
 * an die UEnhancedInputComponent gebunden.
 */
UCLASS(Blueprintable, BlueprintType)
class WORMSCORE_API UWormInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> AimMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Contexts")
	TObjectPtr<UInputMappingContext> NinjaRopeMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Movement")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Camera")
	TObjectPtr<UInputAction> AimToggleAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Weapons")
	TObjectPtr<UInputAction> WeaponCycleAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Weapons")
	TObjectPtr<UInputAction> ChargeFireAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Rope")
	TObjectPtr<UInputAction> FireRopeAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Rope")
	TObjectPtr<UInputAction> RopeLengthAdjustAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Rope")
	TObjectPtr<UInputAction> DetachRopeAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Gadgets")
	TObjectPtr<UInputAction> JetpackAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Gadgets")
	TObjectPtr<UInputAction> ParachuteAction;

	// --- P5.2: Turn-Skip ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Actions|Turn")
	TObjectPtr<UInputAction> SkipTurnAction;
};