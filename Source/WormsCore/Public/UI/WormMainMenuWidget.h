#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WormMainMenuWidget.generated.h"

class UButton;

/**
 * P1.2: Hauptmenü-Widget.
 *
 * Navigation zu Skirmish, OpenWorld, Armory, Map-Creator, Mod-Manager, Settings & Bug-Report.
 * Delegate-basiert, keine harte GameMode-Abhängigkeit.
 */
UCLASS(Blueprintable, HideCategories = "Input")
class WORMSCORE_API UWormMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UWormMainMenuWidget(const FObjectInitializer& ObjectInitializer);

	// --- Hauptmenü-Navigation (Blueprint-implementiert) ---

	/** Schnelles Gefecht (Skirmish): Team-Anzahl, Würmer pro Team, Level, Scheme. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenSkirmishMenu();
	virtual void OpenSkirmishMenu_Implementation();

	/** OpenWorld-Kampagne: Spielstand laden / neues Abenteuer. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenOpenWorldCampaign();
	virtual void OpenOpenWorldCampaign_Implementation();

	/** Armory & Progression: Squad-Perks, Hats, Grabsteine, Voicebanks, Waffen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenArmoryAndProgression();
	virtual void OpenArmoryAndProgression_Implementation();

	/** Map-Creator: Editor starten oder .wmap laden. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenMapCreator();
	virtual void OpenMapCreator_Implementation();

	/** Mod-Manager: Mods aktivieren/deaktivieren, LoadOrder einsehen. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenModManager();
	virtual void OpenModManager_Implementation();

	/** Einstellungen & Bug-Report. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void OpenSettingsAndBugReport();
	virtual void OpenSettingsAndBugReport_Implementation();

	/** Spiel beenden. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MainMenu")
	void QuitGame();
	virtual void QuitGame_Implementation();

	/** Baut das HUD programmatisch auf (C++-Fallback ohne Blueprint). */
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleButtonClicked();

	UFUNCTION()
	void HandleSkirmishClicked();

	UFUNCTION()
	void HandleOpenWorldClicked();

	UFUNCTION()
	void HandleArmoryClicked();

	UFUNCTION()
	void HandleMapCreatorClicked();

	UFUNCTION()
	void HandleModManagerClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleQuitClicked();

protected:
	// --- BP-Widgets (optional, via BindWidget) ---

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnSkirmish;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnOpenWorld;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnArmory;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnMapCreator;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnModManager;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnSettings;

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadWrite, Category = "MainMenu|Widgets")
	TObjectPtr<UButton> BtnQuit;

	// --- C++-Layout-Widgets (via NativeOnInitialized) ---
	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnSkirmish;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnOpenWorld;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnArmory;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnMapCreator;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnModManager;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnSettings;

	UPROPERTY(Transient)
	TObjectPtr<UButton> CppBtnQuit;
};