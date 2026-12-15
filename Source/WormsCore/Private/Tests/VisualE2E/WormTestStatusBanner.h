// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WormTestStatusBanner.generated.h"

class UTextBlock;

/**
 * Leichtgewichtiges Overlay für E2E-Tests.
 * Zeigt aktuellen Testnamen, emulierte Action und PASS/FAIL Status an.
 */
UCLASS()
class UWormTestStatusBanner : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateStatus(const FString& TestName, const FString& Action, const FString& Result);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Widgets")
	TObjectPtr<UTextBlock> TestNameText;

	UPROPERTY(BlueprintReadOnly, Category = "Widgets")
	TObjectPtr<UTextBlock> ActionText;

	UPROPERTY(BlueprintReadOnly, Category = "Widgets")
	TObjectPtr<UTextBlock> ResultText;
};