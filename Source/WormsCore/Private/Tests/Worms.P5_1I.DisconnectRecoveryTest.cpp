#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameMode/WormGameMode.h"
#include "GameMode/WormPlayerState.h"
#include "Movement/WormCharacter.h"
#include "AI/WormAIController.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormsP5_1I_DisconnectRecovery,
	"Worms.P5_1I.DisconnectRecovery",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FWormsP5_1I_DisconnectRecovery::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World created"), World != nullptr))
	{
		return false;
	}

	// Test: bAIOntakeOnDisconnect default.
	AWormGameMode* GameMode = World->SpawnActor<AWormGameMode>();
	if (!TestTrue(TEXT("GameMode spawned"), GameMode != nullptr))
	{
		World->DestroyWorld(false);
		return false;
	}

	TestTrue(TEXT("bAIOntakeOnDisconnect defaults true"), GameMode->bAIOntakeOnDisconnect);

	// Test: AssignAIControllerToWorm with invalid inputs.
	TestFalse(TEXT("AssignAIControllerToWorm fails with null worm"), GameMode->AssignAIControllerToWorm(nullptr, 0));
	TestFalse(TEXT("AssignAIControllerToWorm fails with invalid team"), GameMode->AssignAIControllerToWorm(nullptr, -1));

	GameMode->Destroy();
	World->DestroyWorld(false);

	return true;
}

#endif // !UE_BUILD_SHIPPING