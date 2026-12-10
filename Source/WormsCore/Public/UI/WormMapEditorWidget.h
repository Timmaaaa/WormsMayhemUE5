#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MapEditor/WormMapEditorMode.h"
#include "WormMapEditorWidget.generated.h"

class UButton;
class UCheckBox;
class UComboBoxString;
class UEditableTextBox;
class USlider;
class UTextBlock;

/**
 * In-Game Map-Creator UMG-Widget mit Random-Worm-Map-Generator & Live-Preview-Steuerung.
 */
UCLASS(Blueprintable)
class WORMSCORE_API UWormMapEditorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;

	/** Verbindet das Widget mit dem aktiven AWormMapEditorMode und synchronisiert UI-Werte. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor|UI")
	void BindToEditorMode(AWormMapEditorMode* InEditorMode);

	/** Aktualisiert alle UI-Felder aus dem gebundenen AWormMapEditorMode. */
	UFUNCTION(BlueprintCallable, Category = "MapEditor|UI")
	void RefreshFromEditorMode();

	UFUNCTION(BlueprintPure, Category = "MapEditor|UI")
	AWormMapEditorMode* GetOwningEditorMode() const { return OwningEditorMode.Get(); }

protected:
	UFUNCTION()
	void HandleRandomizeClicked();

	UFUNCTION()
	void HandleSeedTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleBiomeChanged(FString SelectedItem, ESelectInfo::Type SelectionType);

	UFUNCTION()
	void HandleSliderChanged(float Value);

	UFUNCTION()
	void HandleCheckBoxChanged(bool bIsChecked);

	UFUNCTION()
	void HandleGenerateAndEditClicked();

	UFUNCTION()
	void HandleSaveMapClicked();

	UFUNCTION()
	void HandleExportModClicked();

	void PushSettingsToEditorMode();
	void SetStatusMessage(const FString& Message);

	UPROPERTY(Transient)
	TObjectPtr<AWormMapEditorMode> OwningEditorMode;

	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> SeedInputBox;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BtnRandomizeMap;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> BiomeComboBox;

	UPROPERTY(Transient)
	TObjectPtr<USlider> SliderIslandScale;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LabelIslandScale;

	UPROPERTY(Transient)
	TObjectPtr<USlider> SliderCavernDensity;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LabelCavernDensity;

	UPROPERTY(Transient)
	TObjectPtr<USlider> SliderBridgeCount;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LabelBridgeCount;

	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> CheckMirrorSymmetry;

	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> CheckPreviewSpawnsAndBarrels;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BtnGenerateAndEdit;

	UPROPERTY(Transient)
	TObjectPtr<UEditableTextBox> MapNameInputBox;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BtnSaveWmap;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BtnExportMod;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	bool bUpdatingUI = false;
};
