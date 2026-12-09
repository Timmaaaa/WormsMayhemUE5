#include "UI/WormMainMenuWidget.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"

void UWormMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// C++-Fallback: Buttons programmatisch bauen wenn kein Blueprint.
	if (WidgetTree && WidgetTree->RootWidget == nullptr)
	{
		UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		WidgetTree->RootWidget = VBox;

		// Titel
		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Title->SetText(FText::FromString(TEXT("WORMS MAYHEM")));
		Title->SetFontSize(48.0f);
		VBox->AddChildToVerticalBox(Title);

		// Buttons
		auto MakeButton = [&](const FString& Label, TFunction<void()> OnClicked) -> UButton*
		{
			UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			UTextBlock* BtnText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BtnText->SetText(FText::FromString(Label));
			Btn->AddChild(BtnText);
			Btn->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleButtonClicked);
			VBox->AddChildToVerticalBox(Btn);
			return Btn;
		};

		CppBtnSkirmish = MakeButton(TEXT("Schnelles Gefecht"), [this]() { OpenSkirmishMenu(); });
		CppBtnOpenWorld = MakeButton(TEXT("OpenWorld-Kampagne"), [this]() { OpenOpenWorldCampaign(); });
		CppBtnArmory = MakeButton(TEXT("Armory & Progression"), [this]() { OpenArmoryAndProgression(); });
		CppBtnMapCreator = MakeButton(TEXT("Map-Creator"), [this]() { OpenMapCreator(); });
		CppBtnModManager = MakeButton(TEXT("Mod-Manager"), [this]() { OpenModManager(); });
		CppBtnSettings = MakeButton(TEXT("Einstellungen"), [this]() { OpenSettingsAndBugReport(); });
		CppBtnQuit = MakeButton(TEXT("Beenden"), [this]() { QuitGame(); });

		UE_LOG(LogTemp, Log, TEXT("MainMenu: C++-Layout gebaut"));
	}
}

void UWormMainMenuWidget::HandleButtonClicked()
{
	// Placeholder: Button-Click-Event (spätere Navigation).
	UE_LOG(LogTemp, Log, TEXT("MainMenu: Button geklickt"));
}

void UWormMainMenuWidget::OpenSkirmishMenu_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenSkirmishMenu aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::OpenOpenWorldCampaign_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenOpenWorldCampaign aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::OpenArmoryAndProgression_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenArmoryAndProgression aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::OpenMapCreator_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenMapCreator aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::OpenModManager_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenModManager aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::OpenSettingsAndBugReport_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenSettingsAndBugReport aufgerufen"));
	// TODO: BP-Überschreibung oder Widget-Navigation
}

void UWormMainMenuWidget::QuitGame_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: QuitGame aufgerufen"));
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}