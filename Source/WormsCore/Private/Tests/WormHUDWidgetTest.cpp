#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "UObject/UObjectGlobals.h"
#include "GameMode/WormGameMode.h"
#include "UI/WormHUDWidget.h"
#include "Movement/WormCharacter.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"
#include "Turn/WormSchemeAsset.h"

#if !UE_BUILD_SHIPPING

namespace
{
	FGameplayTag HudTurnTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(Name);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormHUDWidgetTest,
	"Worms.UI.HUDWidget.TracksGameModeAndTurnDelegates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormHUDWidgetTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("Test-Welt erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormGameMode* GameMode = TestWorld->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode gespawnt"), GameMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	UWormSchemeAsset* Scheme = NewObject<UWormSchemeAsset>(GameMode);
	Scheme->TurnTimeSeconds = 5.0f;
	GameMode->ActiveScheme = Scheme;

	FString ErrorMessage;
	GameMode->InitGame(TEXT("TestMap"), TEXT(""), ErrorMessage);

	// HUD instanziieren und binden (kein Viewport noetig; Delegate-Pfad headless).
	UWormHUDWidget* HUD = NewObject<UWormHUDWidget>(GetTransientPackage());
	if (!TestTrue(TEXT("HUD-Widget instanziiert"), HUD != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	HUD->BindToGameMode(GameMode);
	TestTrue(TEXT("HUD an GameMode gebunden"), HUD->IsBoundToGameMode());

	// --- Phasenwechsel: HUD spiegelt CurrentPhaseTag ueber OnTurnPhaseChanged ---
	UWormTurnStateMachine* Machine = GameMode->GetTurnStateMachine();
	TestNotNull(TEXT("TurnStateMachine vorhanden"), Machine);

	GameMode->StartTurnCycle();
	TestTrue(TEXT("Nach StartTurnCycle: HUD-Phase = Aim"),
		HUD->CurrentPhaseTag == HudTurnTag(TEXT("Worms.Turn.Aim")));

	GameMode->NotifyShotFired();
	TestTrue(TEXT("Nach NotifyShotFired: HUD-Phase = Retreat"),
		HUD->CurrentPhaseTag == HudTurnTag(TEXT("Worms.Turn.Retreat")));

	GameMode->ForceResolveAndEndTurn();
	TestTrue(TEXT("Nach ForceResolveAndEndTurn: HUD-Phase = TurnEnd"),
		HUD->CurrentPhaseTag == HudTurnTag(TEXT("Worms.Turn.TurnEnd")));

	// --- Wurm-Spawn + Possess: HUD spiegelt Wurm-Zustand ---
	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	GameMode->RegisterWorm(Worm, 0);
	GameMode->PossessNextWorm();

	TestNotNull(TEXT("GameMode: aktiver Wurm gesetzt"), GameMode->GetActiveWorm());
	TestTrue(TEXT("HUD: Wurm-Zustand gespiegelt (Team 0)"),
		HUD->ActiveWormTeamIndex == 0 && HUD->ActiveWormMaxHealth > 0.0f);

	// --- HP-Änderung: HUD folgt (OnDamageTaken-Binding) ---
	const float HealthBefore = Worm->Health;
	Worm->ApplyDamage(25.0f, nullptr);
	TestTrue(TEXT("Wurm-Nahme Schaden"), Worm->Health < HealthBefore);

	// --- Match-Ende: beide Teams leer -> HUD bMatchEnded + Sieger -1 (Unentschieden) ---
	GameMode->RemoveWormFromQueue(Worm);
	TestTrue(TEXT("Nach Eliminierung: HUD matchEnded"), HUD->bMatchEnded);
	TestEqual(TEXT("Unentschieden: WinningTeamIndex = -1"), HUD->WinningTeamIndex, -1);

	// --- Entbinden: keine hängenden Bindings ---
	HUD->UnbindFromGameMode();
	TestFalse(TEXT("Nach Unbind: HUD nicht mehr gebunden"), HUD->IsBoundToGameMode());

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING