#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameState.h"
#include "Communication/WormChatTypes.h"
#include "Communication/WormChatSubsystem.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1F_ChatTypes,
	"Worms.P5_1F.ChatTypes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1F_ChatTypes::RunTest(const FString& Parameters)
{
	// Test: FWormChatMessage defaults.
	FWormChatMessage Msg;
	TestTrue(TEXT("ChatMessage SenderName defaults empty"), Msg.SenderName.IsEmpty());
	TestEqual(TEXT("ChatMessage SenderTeamIndex defaults -1"), Msg.SenderTeamIndex, -1);
	TestEqual(TEXT("ChatMessage Channel defaults Team"), static_cast<int32>(Msg.Channel), static_cast<int32>(EWormChatChannel::Team));
	TestTrue(TEXT("ChatMessage MessageText defaults empty"), Msg.MessageText.IsEmpty());
	TestEqual(TEXT("ChatMessage Timestamp defaults 0"), Msg.Timestamp, 0.0f);

	// Test: FWormTacticalPing defaults.
	FWormTacticalPing Ping;
	TestTrue(TEXT("TacticalPing SenderName defaults empty"), Ping.SenderName.IsEmpty());
	TestEqual(TEXT("TacticalPing PingType defaults Attack"), static_cast<int32>(Ping.PingType), static_cast<int32>(EWormPingType::Attack));
	TestTrue(TEXT("TacticalPing WorldLocation defaults zero"), Ping.WorldLocation.IsNearlyZero());
	TestEqual(TEXT("TacticalPing RemainingLifetime defaults 5.0"), Ping.RemainingLifetime, 5.0f);

	// Test: FWormTauntEvent defaults.
	FWormTauntEvent Event;
	TestTrue(TEXT("TauntEvent TaunterName defaults empty"), Event.TaunterName.IsEmpty());
	TestEqual(TEXT("TauntEvent TauntType defaults Cheer"), static_cast<int32>(Event.TauntType), static_cast<int32>(EWormTauntType::Cheer));
	TestTrue(TEXT("TauntEvent VoicebankId defaults empty"), Event.VoicebankId.IsEmpty());
	TestTrue(TEXT("TauntEvent SourceLocation defaults zero"), Event.SourceLocation.IsNearlyZero());

	// Test: Enum values.
	TestEqual(TEXT("EWormChatChannel::Team value"), static_cast<int32>(EWormChatChannel::Team), 0);
	TestEqual(TEXT("EWormChatChannel::All value"), static_cast<int32>(EWormChatChannel::All), 1);
	TestEqual(TEXT("EWormChatChannel::System value"), static_cast<int32>(EWormChatChannel::System), 2);

	TestEqual(TEXT("EWormPingType::Attack value"), static_cast<int32>(EWormPingType::Attack), 0);
	TestEqual(TEXT("EWormPingType::Defend value"), static_cast<int32>(EWormPingType::Defend), 1);
	TestEqual(TEXT("EWormPingType::Move value"), static_cast<int32>(EWormPingType::Move), 2);
	TestEqual(TEXT("EWormPingType::Danger value"), static_cast<int32>(EWormPingType::Danger), 3);
	TestEqual(TEXT("EWormPingType::Coordinate value"), static_cast<int32>(EWormPingType::Coordinate), 4);

	TestEqual(TEXT("EWormTauntType::Cheer value"), static_cast<int32>(EWormTauntType::Cheer), 0);
	TestEqual(TEXT("EWormTauntType::Taunt value"), static_cast<int32>(EWormTauntType::Taunt), 1);
	TestEqual(TEXT("EWormTauntType::Victory value"), static_cast<int32>(EWormTauntType::Victory), 4);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1F_GameStateChatRPCs,
	"Worms.P5_1F.GameStateChatRPCs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1F_GameStateChatRPCs::RunTest(const FString& Parameters)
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

	// Test: Multicast_ChatMessage validation.
	FWormChatMessage ValidMsg;
	ValidMsg.SenderName = TEXT("TestPlayer");
	ValidMsg.MessageText = TEXT("Hello Team!");
	TestTrue(TEXT("Valid chat message passes validation"), GameState->Validate_ChatMessage(ValidMsg));

	FWormChatMessage EmptyMsg;
	EmptyMsg.SenderName = TEXT("TestPlayer");
	EmptyMsg.MessageText = TEXT("");
	TestFalse(TEXT("Empty chat message fails validation"), GameState->Validate_ChatMessage(EmptyMsg));

	// Test: Multicast_TacticalPing validation.
	FWormTacticalPing ValidPing;
	ValidPing.SenderName = TEXT("TestPlayer");
	TestTrue(TEXT("Valid tactical ping passes validation"), GameState->Validate_TacticalPing(ValidPing));

	FWormTacticalPing EmptyPing;
	EmptyPing.SenderName = TEXT("");
	TestFalse(TEXT("Empty tactical ping fails validation"), GameState->Validate_TacticalPing(EmptyPing));

	// Test: Multicast_TauntEvent validation.
	FWormTauntEvent ValidEvent;
	ValidEvent.TaunterName = TEXT("TestWorm");
	TestTrue(TEXT("Valid taunt event passes validation"), GameState->Validate_TauntEvent(ValidEvent));

	FWormTauntEvent EmptyEvent;
	EmptyEvent.TaunterName = TEXT("");
	TestFalse(TEXT("Empty taunt event fails validation"), GameState->Validate_TauntEvent(EmptyEvent));

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1F_ChatSubsystem,
	"Worms.P5_1F.ChatSubsystem",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1F_ChatSubsystem::RunTest(const FString& Parameters)
{
	// Test: EventTag mapping.
	TestEqual(TEXT("Cheer maps to Cheer"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Cheer), FString(TEXT("Cheer")));
	TestEqual(TEXT("Taunt maps to Taunt"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Taunt), FString(TEXT("Taunt")));
	TestEqual(TEXT("Laff maps to Laff"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Laff), FString(TEXT("Laff")));
	TestEqual(TEXT("Pain maps to Pain"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Pain), FString(TEXT("Pain")));
	TestEqual(TEXT("Victory maps to Victory"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Victory), FString(TEXT("Victory")));
	TestEqual(TEXT("Defeat maps to Defeat"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Defeat), FString(TEXT("Defeat")));
	TestEqual(TEXT("Greet maps to Greet"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Greet), FString(TEXT("Greet")));
	TestEqual(TEXT("Special maps to Special"), UWormChatSubsystem::GetEventTagForTauntType(EWormTauntType::Special), FString(TEXT("Special")));

	return true;
}

#endif // !UE_BUILD_SHIPPING