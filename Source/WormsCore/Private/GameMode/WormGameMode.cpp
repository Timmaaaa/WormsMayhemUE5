#include "GameMode/WormGameMode.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateAim.h"
#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStatePostActionResolve.h"
#include "Turn/WormTurnStateTurnStart.h"
#include "Turn/WormTurnStateTurnEnd.h"
#include "Movement/WormCharacter.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormIslandGenerator.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"

AWormGameMode::AWormGameMode()
{
	TurnStateMachine = CreateDefaultSubobject<UWormTurnStateMachine>(TEXT("TurnStateMachine"));
}

void AWormGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	TurnStates.Empty();
	TurnStates.Add(NewObject<UWormTurnStateTurnStart>(this));
	TurnStates.Add(NewObject<UWormTurnStateAim>(this));
	TurnStates.Add(NewObject<UWormTurnStatePostActionResolve>(this));
	TurnStates.Add(NewObject<UWormTurnStateRetreat>(this));
	TurnStates.Add(NewObject<UWormTurnStateTurnEnd>(this));

	if (TurnStateMachine)
	{
		for (const TObjectPtr<UWormTurnStateBase>& State : TurnStates)
		{
			TurnStateMachine->RegisterState(State);
		}
	}

	if (ActiveScheme)
	{
		TurnTimeRemaining = ActiveScheme->TurnTimeSeconds;
	}
}

void AWormGameMode::StartPlay()
{
	Super::StartPlay();

	SpawnVoxelIsland();
	SpawnWormsAtPlayerStarts();
	SetupTeamQueues();
	StartNextTurn();
}

void AWormGameMode::SpawnVoxelIsland()
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWormVoxelWorld* VoxelWorld = GetWorld()->SpawnActor<AWormVoxelWorld>(
		FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!VoxelWorld)
	{
		UE_LOG(LogTemp, Error, TEXT("WormGameMode: Voxel-Welt konnte nicht gespawnt werden"));
		return;
	}

	VoxelWorld->InitializeWorld([](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
	{
		Chunk.InitializeFromDensityFunction([](const FVector& WorldPos)
		{
			return WormsIsland::EvalIslandDensity(WorldPos, WormsIsland::FWormIslandParams());
		});
	});

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Voxel-Insel initialisiert (%dx%dx%d Chunks)"),
		VoxelWorld->ChunkGridDimensions.X, VoxelWorld->ChunkGridDimensions.Y, VoxelWorld->ChunkGridDimensions.Z);
}

void AWormGameMode::SpawnWormsAtPlayerStarts()
{
	int32 NextTeamIndex = 0;

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		const APlayerStart* Start = *It;
		if (!Start)
		{
			continue;
		}

		// Oberkante analytisch bestimmen: async Meshing ist zu StartPlay-Zeit noch nicht fertig
		// (5.8: ActorLocation/ActorRotation sind gekapselt, nur Getter offen)
		const FVector StartLocation = Start->GetActorLocation();
		const WormsIsland::FWormIslandParams IslandParams;
		const float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(StartLocation.X, StartLocation.Y, IslandParams);
		const FVector SpawnLocation(StartLocation.X, StartLocation.Y, SurfaceZ + 100.0f);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AWormCharacter* Worm = GetWorld()->SpawnActor<AWormCharacter>(
			AWormCharacter::StaticClass(), SpawnLocation, Start->GetActorRotation(), SpawnParams);
		if (Worm)
		{
			Worm->TeamIndex = NextTeamIndex;
			NextTeamIndex = (NextTeamIndex + 1) % 2;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Wurf Team %d bei (%.0f, %.0f, %.0f) gespawnt"),
				Worm->TeamIndex, SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z);
		}
	}
}

void AWormGameMode::SetupTeamQueues()
{
	Team0Queue.Reset();
	Team1Queue.Reset();

	for (TActorIterator<AWormCharacter> It(GetWorld()); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (Worm)
		{
			if (Worm->TeamIndex == 0)
			{
				Team0Queue.Add(Worm);
			}
			else
			{
				Team1Queue.Add(Worm);
			}
		}
	}
}

void AWormGameMode::RegisterWorm(AWormCharacter* Worm, int32 InTeamIndex)
{
	if (!Worm)
	{
		return;
	}

	Worm->TeamIndex = InTeamIndex;
	if (InTeamIndex == 0)
	{
		Team0Queue.Add(Worm);
	}
	else
	{
		Team1Queue.Add(Worm);
	}
}

void AWormGameMode::StartNextTurn()
{
	TurnTimeRemaining = ActiveScheme ? ActiveScheme->TurnTimeSeconds : 45.0f;
	bTurnActive = true;

	if (UWormTurnStateBase* StartState = TurnStateMachine ? TurnStateMachine->FindStateByTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnStart"))) : nullptr)
	{
		TurnStateMachine->TransitionState(StartState);
	}

	PossessNextWorm();
}

void AWormGameMode::EndCurrentTurn()
{
	bTurnActive = false;

	if (TurnStateMachine)
	{
		if (UWormTurnStateBase* EndState = TurnStateMachine->FindStateByTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.TurnEnd"))))
		{
			TurnStateMachine->TransitionState(EndState);
		}
	}

	OnTurnEnded.Broadcast();
	PossessNextWorm();
}

void AWormGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bTurnActive || !ActiveScheme)
	{
		return;
	}

	TurnTimeRemaining -= DeltaSeconds;
	if (TurnTimeRemaining <= 0.0f)
	{
		EndCurrentTurn();
	}

	if (TurnStateMachine)
	{
		TurnStateMachine->TickComponent(DeltaSeconds, LEVELTICK_All, nullptr);
	}
}

void AWormGameMode::PossessNextWorm()
{
	const TArray<TObjectPtr<AWormCharacter>>& CurrentTeam =
		(CurrentTeamIndex == 0) ? Team0Queue : Team1Queue;

	if (CurrentTeam.IsEmpty())
	{
		return;
	}

	if (CurrentWormIndex >= CurrentTeam.Num())
	{
		CurrentWormIndex = 0;
		CurrentTeamIndex = (CurrentTeamIndex + 1) % 2;
	}

	const TArray<TObjectPtr<AWormCharacter>>& UpdatedTeam =
		(CurrentTeamIndex == 0) ? Team0Queue : Team1Queue;

	if (UpdatedTeam.IsValidIndex(CurrentWormIndex))
	{
		AWormCharacter* NextWorm = UpdatedTeam[CurrentWormIndex].Get();
		if (NextWorm)
		{
			APlayerController* PC = GetWorld()->GetFirstPlayerController();
			if (PC)
			{
				PC->Possess(NextWorm);
			}

			ActiveWorm = NextWorm;
			OnWormPossessed.Broadcast(NextWorm);
		}
	}

	++CurrentWormIndex;
}

FGameplayTag AWormGameMode::GetCurrentPhaseTag() const
{
	return TurnStateMachine ? TurnStateMachine->GetCurrentPhaseTag() : FGameplayTag();
}