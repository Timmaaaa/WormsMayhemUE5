#include "UI/WormMainMenuWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"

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