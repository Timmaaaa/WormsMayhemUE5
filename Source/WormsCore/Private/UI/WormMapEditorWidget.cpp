#include "UI/WormMapEditorWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"

void UWormMapEditorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget != nullptr)
	{
		return;
	}

	UVerticalBox* RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	WidgetTree->RootWidget = RootBox;

	auto AddLabel = [&](const FString& Text) -> UTextBlock*
	{
		UTextBlock* TB = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TB->SetText(FText::FromString(Text));
		RootBox->AddChildToVerticalBox(TB);
		return TB;
	};

	UTextBlock* Header = AddLabel(TEXT("Random Worm Map Generator + Live Preview"));
	Header->SetFontSize(20.0f);

	// Seed + Randomize
	UHorizontalBox* SeedRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	RootBox->AddChildToVerticalBox(SeedRow);

	SeedInputBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	SeedInputBox->SetText(FText::FromString(TEXT("1337")));
	SeedInputBox->OnTextCommitted.AddDynamic(this, &UWormMapEditorWidget::HandleSeedTextCommitted);
	SeedRow->AddChildToHorizontalBox(SeedInputBox);

	BtnRandomizeMap = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* RandLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	RandLabel->SetText(FText::FromString(TEXT("Randomize Map")));
	BtnRandomizeMap->AddChild(RandLabel);
	BtnRandomizeMap->OnClicked.AddDynamic(this, &UWormMapEditorWidget::HandleRandomizeClicked);
	SeedRow->AddChildToHorizontalBox(BtnRandomizeMap);

	// Biome Selector
	AddLabel(TEXT("Biome / Theme:"));
	BiomeComboBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
	BiomeComboBox->AddOption(TEXT("Classic Atoll"));
	BiomeComboBox->AddOption(TEXT("Sunbleached Atoll"));
	BiomeComboBox->AddOption(TEXT("Ironclad Foundry"));
	BiomeComboBox->AddOption(TEXT("Obsidian Caldera"));
	BiomeComboBox->SetSelectedOption(TEXT("Classic Atoll"));
	BiomeComboBox->OnSelectionChanged.AddDynamic(this, &UWormMapEditorWidget::HandleBiomeChanged);
	RootBox->AddChildToVerticalBox(BiomeComboBox);

	// IslandScale
	LabelIslandScale = AddLabel(TEXT("Island Scale: 1.00"));
	SliderIslandScale = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	SliderIslandScale->SetMinValue(0.5f);
	SliderIslandScale->SetMaxValue(2.5f);
	SliderIslandScale->SetValue(1.0f);
	SliderIslandScale->OnValueChanged.AddDynamic(this, &UWormMapEditorWidget::HandleSliderChanged);
	RootBox->AddChildToVerticalBox(SliderIslandScale);

	// CavernDensity
	LabelCavernDensity = AddLabel(TEXT("Cavern Density: 0.20"));
	SliderCavernDensity = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	SliderCavernDensity->SetMinValue(0.0f);
	SliderCavernDensity->SetMaxValue(1.0f);
	SliderCavernDensity->SetValue(0.2f);
	SliderCavernDensity->OnValueChanged.AddDynamic(this, &UWormMapEditorWidget::HandleSliderChanged);
	RootBox->AddChildToVerticalBox(SliderCavernDensity);

	// BridgeCount
	LabelBridgeCount = AddLabel(TEXT("Bridge Count: 1"));
	SliderBridgeCount = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	SliderBridgeCount->SetMinValue(0.0f);
	SliderBridgeCount->SetMaxValue(4.0f);
	SliderBridgeCount->SetStepSize(1.0f);
	SliderBridgeCount->SetValue(1.0f);
	SliderBridgeCount->OnValueChanged.AddDynamic(this, &UWormMapEditorWidget::HandleSliderChanged);
	RootBox->AddChildToVerticalBox(SliderBridgeCount);

	// Checkboxes
	CheckMirrorSymmetry = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	UTextBlock* MirrorLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	MirrorLabel->SetText(FText::FromString(TEXT("Mirror Symmetry")));
	CheckMirrorSymmetry->AddChild(MirrorLabel);
	CheckMirrorSymmetry->OnCheckStateChanged.AddDynamic(this, &UWormMapEditorWidget::HandleCheckBoxChanged);
	RootBox->AddChildToVerticalBox(CheckMirrorSymmetry);

	CheckPreviewSpawnsAndBarrels = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	UTextBlock* SpawnsLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SpawnsLabel->SetText(FText::FromString(TEXT("Preview Spawns & Barrels")));
	CheckPreviewSpawnsAndBarrels->AddChild(SpawnsLabel);
	CheckPreviewSpawnsAndBarrels->SetIsChecked(true);
	CheckPreviewSpawnsAndBarrels->OnCheckStateChanged.AddDynamic(this, &UWormMapEditorWidget::HandleCheckBoxChanged);
	RootBox->AddChildToVerticalBox(CheckPreviewSpawnsAndBarrels);

	// Generate & Edit (Bake)
	BtnGenerateAndEdit = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* BakeLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	BakeLabel->SetText(FText::FromString(TEXT("Generate & Edit")));
	BtnGenerateAndEdit->AddChild(BakeLabel);
	BtnGenerateAndEdit->OnClicked.AddDynamic(this, &UWormMapEditorWidget::HandleGenerateAndEditClicked);
	RootBox->AddChildToVerticalBox(BtnGenerateAndEdit);

	// Map Name + Save / Export
	MapNameInputBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	MapNameInputBox->SetText(FText::FromString(TEXT("CustomWormMap")));
	RootBox->AddChildToVerticalBox(MapNameInputBox);

	UHorizontalBox* SaveRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	RootBox->AddChildToVerticalBox(SaveRow);

	BtnSaveWmap = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* SaveLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	SaveLabel->SetText(FText::FromString(TEXT("Save .wmap")));
	BtnSaveWmap->AddChild(SaveLabel);
	BtnSaveWmap->OnClicked.AddDynamic(this, &UWormMapEditorWidget::HandleSaveMapClicked);
	SaveRow->AddChildToHorizontalBox(BtnSaveWmap);

	BtnExportMod = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	UTextBlock* ExportLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ExportLabel->SetText(FText::FromString(TEXT("Export Mod")));
	BtnExportMod->AddChild(ExportLabel);
	BtnExportMod->OnClicked.AddDynamic(this, &UWormMapEditorWidget::HandleExportModClicked);
	SaveRow->AddChildToHorizontalBox(BtnExportMod);

	StatusText = AddLabel(TEXT("Live Preview Ready"));
}

void UWormMapEditorWidget::BindToEditorMode(AWormMapEditorMode* InEditorMode)
{
	OwningEditorMode = InEditorMode;
	RefreshFromEditorMode();
}

void UWormMapEditorWidget::RefreshFromEditorMode()
{
	if (!OwningEditorMode)
	{
		return;
	}

	bUpdatingUI = true;
	const FWormMapGeneratorSettings& Settings = OwningEditorMode->GetGeneratorSettings();

	if (SeedInputBox)
	{
		SeedInputBox->SetText(FText::FromString(FString::FromInt(Settings.Seed)));
	}
	if (BiomeComboBox)
	{
		switch (Settings.Biome)
		{
		case EWormMapBiome::ClassicAtoll: BiomeComboBox->SetSelectedOption(TEXT("Classic Atoll")); break;
		case EWormMapBiome::SunbleachedAtoll: BiomeComboBox->SetSelectedOption(TEXT("Sunbleached Atoll")); break;
		case EWormMapBiome::IroncladFoundry: BiomeComboBox->SetSelectedOption(TEXT("Ironclad Foundry")); break;
		case EWormMapBiome::ObsidianCaldera: BiomeComboBox->SetSelectedOption(TEXT("Obsidian Caldera")); break;
		}
	}
	if (SliderIslandScale)
	{
		SliderIslandScale->SetValue(Settings.IslandScale);
	}
	if (LabelIslandScale)
	{
		LabelIslandScale->SetText(FText::FromString(FString::Printf(TEXT("Island Scale: %.2f"), Settings.IslandScale)));
	}
	if (SliderCavernDensity)
	{
		SliderCavernDensity->SetValue(Settings.CavernDensity);
	}
	if (LabelCavernDensity)
	{
		LabelCavernDensity->SetText(FText::FromString(FString::Printf(TEXT("Cavern Density: %.2f"), Settings.CavernDensity)));
	}
	if (SliderBridgeCount)
	{
		SliderBridgeCount->SetValue(static_cast<float>(Settings.BridgeCount));
	}
	if (LabelBridgeCount)
	{
		LabelBridgeCount->SetText(FText::FromString(FString::Printf(TEXT("Bridge Count: %d"), Settings.BridgeCount)));
	}
	if (CheckMirrorSymmetry)
	{
		CheckMirrorSymmetry->SetIsChecked(Settings.bMirrorSymmetry);
	}
	if (CheckPreviewSpawnsAndBarrels)
	{
		CheckPreviewSpawnsAndBarrels->SetIsChecked(Settings.bPreviewSpawnsAndBarrels);
	}

	SetStatusMessage(OwningEditorMode->IsPreviewBaked()
		? TEXT("Baked to Editable Terrain")
		: FString::Printf(TEXT("Preview Seed %d (%d markers)"), Settings.Seed, OwningEditorMode->GetPreviewMarkers().Num()));

	bUpdatingUI = false;
}

void UWormMapEditorWidget::HandleRandomizeClicked()
{
	if (OwningEditorMode)
	{
		OwningEditorMode->RandomizeMap();
	}
}

void UWormMapEditorWidget::HandleSeedTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (!bUpdatingUI)
	{
		PushSettingsToEditorMode();
	}
}

void UWormMapEditorWidget::HandleBiomeChanged(FString SelectedItem, ESelectInfo::Type SelectionType)
{
	if (!bUpdatingUI)
	{
		PushSettingsToEditorMode();
	}
}

void UWormMapEditorWidget::HandleSliderChanged(float Value)
{
	if (!bUpdatingUI)
	{
		PushSettingsToEditorMode();
	}
}

void UWormMapEditorWidget::HandleCheckBoxChanged(bool bIsChecked)
{
	if (!bUpdatingUI)
	{
		PushSettingsToEditorMode();
	}
}

void UWormMapEditorWidget::HandleGenerateAndEditClicked()
{
	if (OwningEditorMode)
	{
		OwningEditorMode->BakePreviewToEditableWorld();
	}
}

void UWormMapEditorWidget::HandleSaveMapClicked()
{
	if (!OwningEditorMode)
	{
		return;
	}
	const FString MapName = MapNameInputBox ? MapNameInputBox->GetText().ToString() : TEXT("CustomWormMap");
	FString SavedPath;
	if (OwningEditorMode->SaveCustomMap(MapName, SavedPath))
	{
		SetStatusMessage(FString::Printf(TEXT("Saved: %s"), *SavedPath));
	}
}

void UWormMapEditorWidget::HandleExportModClicked()
{
	if (!OwningEditorMode)
	{
		return;
	}
	const FString MapName = MapNameInputBox ? MapNameInputBox->GetText().ToString() : TEXT("CustomWormMap");
	FString ModDir;
	if (OwningEditorMode->ExportToMod(MapName, ModDir))
	{
		SetStatusMessage(FString::Printf(TEXT("Exported Mod: %s"), *ModDir));
	}
}

void UWormMapEditorWidget::PushSettingsToEditorMode()
{
	if (!OwningEditorMode)
	{
		return;
	}

	FWormMapGeneratorSettings NewSettings = OwningEditorMode->GetGeneratorSettings();

	if (SeedInputBox)
	{
		const FString SeedStr = SeedInputBox->GetText().ToString();
		if (SeedStr.IsNumeric())
		{
			NewSettings.Seed = FCString::Atoi(*SeedStr);
		}
	}

	if (BiomeComboBox)
	{
		const FString Selected = BiomeComboBox->GetSelectedOption();
		if (Selected == TEXT("Sunbleached Atoll")) NewSettings.Biome = EWormMapBiome::SunbleachedAtoll;
		else if (Selected == TEXT("Ironclad Foundry")) NewSettings.Biome = EWormMapBiome::IroncladFoundry;
		else if (Selected == TEXT("Obsidian Caldera")) NewSettings.Biome = EWormMapBiome::ObsidianCaldera;
		else NewSettings.Biome = EWormMapBiome::ClassicAtoll;
	}

	if (SliderIslandScale)
	{
		NewSettings.IslandScale = SliderIslandScale->GetValue();
	}
	if (SliderCavernDensity)
	{
		NewSettings.CavernDensity = SliderCavernDensity->GetValue();
	}
	if (SliderBridgeCount)
	{
		NewSettings.BridgeCount = FMath::RoundToInt(SliderBridgeCount->GetValue());
	}
	if (CheckMirrorSymmetry)
	{
		NewSettings.bMirrorSymmetry = CheckMirrorSymmetry->IsChecked();
	}
	if (CheckPreviewSpawnsAndBarrels)
	{
		NewSettings.bPreviewSpawnsAndBarrels = CheckPreviewSpawnsAndBarrels->IsChecked();
	}

	OwningEditorMode->SetGeneratorSettings(NewSettings);
}

void UWormMapEditorWidget::SetStatusMessage(const FString& Message)
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(Message));
	}
}
