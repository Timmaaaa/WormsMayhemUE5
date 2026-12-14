#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameState.h"
#include "GameMode/WormPlayerState.h"
#include "GameMode/WormGameMode.h"
#include "Replay/WormKillcamTypes.h"
#include "Movement/WormCharacter.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1H_KillcamTypes,
	"Worms.P5_1H.KillcamTypes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1H_KillcamTypes::RunTest(const FString& Parameters)
{
	// Test: EWormKillcamTriggerType enum values.
	TestEqual(TEXT("MultiKill enum value"), static_cast<int32>(EWormKillcamTriggerType::MultiKill), 0);
	TestEqual(TEXT("Environmental enum value"), static_cast<int32>(EWormKillcamTriggerType::Environmental), 1);
	TestEqual(TEXT("FinalBlow enum value"), static_cast<int32>(EWormKillcamTriggerType::FinalBlow), 2);

	// Test: FWormKillcamTriggerEvent defaults.
	FWormKillcamTriggerEvent Event;
	TestEqual(TEXT("TriggerType defaults MultiKill"), static_cast<int32>(Event.TriggerType), static_cast<int32>(EWormKillcamTriggerType::MultiKill));
	TestEqual(TEXT("KillerPlayerStateId defaults -1"), Event.KillerPlayerStateId, -1);
	TestEqual(TEXT("VictimPlayerStateId defaults -1"), Event.VictimPlayerStateId, -1);
	TestEqual(TEXT("MultiKillCount defaults 0"), Event.MultiKillCount, 0);
	TestTrue(TEXT("KillLocation defaults zero"), Event.KillLocation.IsZero());
	TestEqual(TEXT("KillerTeamIndex defaults -1"), Event.KillerTeamIndex, -1);
	TestFalse(TEXT("bIsFinalKill defaults false"), Event.bIsFinalKill);

	// Test: IsValid() — MultiKill requires count >= 2.
	Event.TriggerType = EWormKillcamTriggerType::MultiKill;
	Event.MultiKillCount = 1;
	TestFalse(TEXT("MultiKill invalid with count 1"), Event.IsValid());

	Event.MultiKillCount = 2;
	TestTrue(TEXT("MultiKill valid with count 2"), Event.IsValid());

	Event.MultiKillCount = 5;
	TestTrue(TEXT("MultiKill valid with count 5"), Event.IsValid());

	// Test: IsValid() — Environmental requires KillerPlayerStateId == -1.
	Event.TriggerType = EWormKillcamTriggerType::Environmental;
	Event.KillerPlayerStateId = 3;
	TestFalse(TEXT("Environmental invalid with killer set"), Event.IsValid());

	Event.KillerPlayerStateId = -1;
	TestTrue(TEXT("Environmental valid with no killer"), Event.IsValid());

	// Test: IsValid() — FinalBlow always valid.
	Event.TriggerType = EWormKillcamTriggerType::FinalBlow;
	Event.bIsFinalKill = true;
	TestTrue(TEXT("FinalBlow valid"), Event.IsValid());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1H_GameStateKillcam,
	"Worms.P5_1H.GameStateKillcam",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1H_GameStateKillcam::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	AWormGameState* GameState = World->SpawnActor<AWormGameState>();
	if (!TestTrue(TEXT("GameState spawned"), GameState != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	// Test: Multicast_KillcamTrigger_Validate via IsValid().
	FWormKillcamTriggerEvent ValidEvent;
	ValidEvent.TriggerType = EWormKillcamTriggerType::MultiKill;
	ValidEvent.MultiKillCount = 3;
	ValidEvent.KillerPlayerStateId = 1;
	ValidEvent.VictimPlayerStateId = 2;
	ValidEvent.KillLocation = FVector(100.0f, 200.0f, 50.0f);
	ValidEvent.KillerTeamIndex = 0;

	TestTrue(TEXT("Valid MultiKill event passes validation"), ValidEvent.IsValid());

	FWormKillcamTriggerEvent InvalidEvent;
	InvalidEvent.TriggerType = EWormKillcamTriggerType::MultiKill;
	InvalidEvent.MultiKillCount = 1; // Below threshold.

	TestFalse(TEXT("Invalid MultiKill event (count 1) fails validation"), InvalidEvent.IsValid());

	// Test: Environmental event with wrong killer.
	FWormKillcamTriggerEvent EnvEvent;
	EnvEvent.TriggerType = EWormKillcamTriggerType::Environmental;
	EnvEvent.KillerPlayerStateId = 5; // Should be -1 for environmental.

	TestFalse(TEXT("Environmental event with killer set fails validation"), EnvEvent.IsValid());

	EnvEvent.KillerPlayerStateId = -1;
	TestTrue(TEXT("Environmental event with no killer passes validation"), EnvEvent.IsValid());

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING