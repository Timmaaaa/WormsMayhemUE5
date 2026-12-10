#include "UI/WormMainMenuWidget.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Kismet/GameplayStatics.h"

UWormMainMenuWidget::UWormMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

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
		auto MakeButton = [&](const FString& Label) -> UButton*
		{
			UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			UTextBlock* BtnText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			BtnText->SetText(FText::FromString(Label));
			BtnText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
			Btn->AddChild(BtnText);
			VBox->AddChildToVerticalBox(Btn);
			return Btn;
		};

		CppBtnSkirmish = MakeButton(TEXT("Schnelles Gefecht (Skirmish) -> Start"));
		CppBtnSkirmish->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleSkirmishClicked);

		CppBtnOpenWorld = MakeButton(TEXT("OpenWorld-Kampagne"));
		CppBtnOpenWorld->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleOpenWorldClicked);

		CppBtnArmory = MakeButton(TEXT("Armory & Progression"));
		CppBtnArmory->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleArmoryClicked);

		CppBtnMapCreator = MakeButton(TEXT("Map-Creator"));
		CppBtnMapCreator->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleMapCreatorClicked);

		CppBtnModManager = MakeButton(TEXT("Mod-Manager"));
		CppBtnModManager->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleModManagerClicked);

		CppBtnSettings = MakeButton(TEXT("Einstellungen"));
		CppBtnSettings->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleSettingsClicked);

		CppBtnQuit = MakeButton(TEXT("Beenden"));
		CppBtnQuit->OnClicked.AddDynamic(this, &UWormMainMenuWidget::HandleQuitClicked);

		UE_LOG(LogTemp, Log, TEXT("MainMenu: C++-Layout gebaut"));
	}
}

void UWormMainMenuWidget::HandleButtonClicked()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: Button geklickt"));
}

void UWormMainMenuWidget::HandleSkirmishClicked() { OpenSkirmishMenu(); }
void UWormMainMenuWidget::HandleOpenWorldClicked() { OpenOpenWorldCampaign(); }
void UWormMainMenuWidget::HandleArmoryClicked() { OpenArmoryAndProgression(); }
void UWormMainMenuWidget::HandleMapCreatorClicked() { OpenMapCreator(); }
void UWormMainMenuWidget::HandleModManagerClicked() { OpenModManager(); }
void UWormMainMenuWidget::HandleSettingsClicked() { OpenSettingsAndBugReport(); }
void UWormMainMenuWidget::HandleQuitClicked() { QuitGame(); }

void UWormMainMenuWidget::OpenSkirmishMenu_Implementation()
{
	UE_LOG(LogTemp, Log, TEXT("MainMenu: OpenSkirmishMenu -> /Game/Maps/TestIsland"));
	// Remove widget from viewport BEFORE OpenLevel so Slate focus is released.
	RemoveFromParent();

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->bShowMouseCursor = false;
		PC->SetInputMode(FInputModeGameOnly());
	}
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Maps/TestIsland"));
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