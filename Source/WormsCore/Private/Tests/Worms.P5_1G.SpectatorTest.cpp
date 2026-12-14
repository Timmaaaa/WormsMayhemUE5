#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameState.h"
#include "GameMode/WormPlayerState.h"
#include "GameMode/WormSpectatorState.h"
#include "GameFramework/PlayerController.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1G_SpectatorState,
	"Worms.P5_1G.SpectatorState",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1G_SpectatorState::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Test: SpectatorState defaults.
	AWormSpectatorPlayerState* SpecState = World->SpawnActor<AWormSpectatorPlayerState>();
	if (!TestTrue(TEXT("SpectatorState spawned"), SpecState != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	TestEqual(TEXT("SpectatorMode defaults FreeFly"), static_cast<int32>(SpecState->SpectatorMode), static_cast<int32>(EWormSpectatorMode::FreeFly));
	TestTrue(TEXT("ObservedWorm defaults null"), SpecState->ObservedWorm == nullptr);
	TestTrue(TEXT("ObservedProjectile defaults null"), SpecState->ObservedProjectile == nullptr);
	TestFalse(TEXT("bSpectatorActive defaults false"), SpecState->bSpectatorActive);

	// Test: SetSpectatorMode.
	SpecState->SetSpectatorMode(EWormSpectatorMode::FollowWorm);
	TestEqual(TEXT("SpectatorMode set FollowWorm"), static_cast<int32>(SpecState->SpectatorMode), static_cast<int32>(EWormSpectatorMode::FollowWorm));

	SpecState->SetSpectatorMode(EWormSpectatorMode::FollowProjectile);
	TestEqual(TEXT("SpectatorMode set FollowProjectile"), static_cast<int32>(SpecState->SpectatorMode), static_cast<int32>(EWormSpectatorMode::FollowProjectile));

	// Test: MarkAsSpectator.
	SpecState->MarkAsSpectator();
	TestTrue(TEXT("MarkAsSpectator sets bSpectatorActive"), SpecState->bSpectatorActive);
	TestEqual(TEXT("MarkAsSpectator sets FollowWorm mode"), static_cast<int32>(SpecState->SpectatorMode), static_cast<int32>(EWormSpectatorMode::FollowWorm));

	// Test: CanRejoin.
	TestTrue(TEXT("CanRejoin returns true when spectator"), SpecState->CanRejoin());

	// Test: PlayerState spectator flag.
	AWormPlayerState* PS = World->SpawnActor<AWormPlayerState>();
	if (!TestTrue(TEXT("PlayerState spawned"), PS != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	TestFalse(TEXT("PlayerState GetIsSpectator defaults false"), PS->GetIsSpectator());
	PS->SetIsSpectator(true);
	TestTrue(TEXT("PlayerState SetIsSpectator true"), PS->GetIsSpectator());
	TestEqual(TEXT("PlayerState GetTeamIndex returns TeamIndex"), PS->GetTeamIndex(), 0);

	SpecState->Destroy();
	PS->Destroy();
	World->DestroyWorld(false);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1G_GameStateSpectator,
	"Worms.P5_1G.GameStateSpectator",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1G_GameStateSpectator::RunTest(const FString& Parameters)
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

	// Test: SpectatorCount defaults.
	TestEqual(TEXT("SpectatorCount defaults 0"), GameState->SpectatorCount, 0);

	// Test: UpdateSpectatorCount.
	GameState->UpdateSpectatorCount(3);
	TestEqual(TEXT("UpdateSpectatorCount sets count"), GameState->SpectatorCount, 3);

	GameState->UpdateSpectatorCount(1);
	TestEqual(TEXT("UpdateSpectatorCount updates count"), GameState->SpectatorCount, 1);

	// Test: Multicast_SpectatorModeUpdate validation.
	TestTrue(TEXT("Valid spectator mode update (FreeFly)"), GameState->Multicast_SpectatorModeUpdate_Validate(1, 0));
	TestTrue(TEXT("Valid spectator mode update (FollowWorm)"), GameState->Multicast_SpectatorModeUpdate_Validate(1, 1));
	TestTrue(TEXT("Valid spectator mode update (FollowProjectile)"), GameState->Multicast_SpectatorModeUpdate_Validate(1, 2));
	TestFalse(TEXT("Invalid spectator mode update (negative)"), GameState->Multicast_SpectatorModeUpdate_Validate(1, -1));
	TestFalse(TEXT("Invalid spectator mode update (too high)"), GameState->Multicast_SpectatorModeUpdate_Validate(1, 3));

	GameState->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING