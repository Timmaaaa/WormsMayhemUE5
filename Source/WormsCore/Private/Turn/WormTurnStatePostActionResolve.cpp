#include "Turn/WormTurnStatePostActionResolve.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/IWormSimulationBlocker.h"
#include "Voxel/WormVoxelWorld.h"
#include "GameMode/WormGameMode.h"
#include "EngineUtils.h"
#include "WormsCoreTags.h"

UWormTurnStatePostActionResolve::UWormTurnStatePostActionResolve()
{
	PhaseTag = Worms_Turn_PostActionResolve;
}

void UWormTurnStatePostActionResolve::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	PhaseTag = Worms_Turn_PostActionResolve;
	TimeInState = 0.0f;
	bResolveComplete = false;
}

void UWormTurnStatePostActionResolve::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	if (bResolveComplete || !Machine)
	{
		return;
	}

	bool bAllSettled = true;
	FString UnsettledNames;

	if (UWorld* World = Machine->GetWorld())
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (!Actor || !IsValid(Actor))
			{
				continue;
			}
			if (Actor->GetClass()->ImplementsInterface(UWormSimulationBlocker::StaticClass()))
			{
				const IWormSimulationBlocker* NativeBlocker = Cast<IWormSimulationBlocker>(Actor);
				const bool bSettled = NativeBlocker
					? NativeBlocker->IsSimulationSettled_Implementation()
					: IWormSimulationBlocker::Execute_IsSimulationSettled(Actor);
				if (!bSettled)
				{
					bAllSettled = false;
					if (!UnsettledNames.IsEmpty())
					{
						UnsettledNames += TEXT(", ");
					}
					UnsettledNames += Actor->GetName();
				}
			}
		}

		for (TActorIterator<AWormVoxelWorld> It(World); It; ++It)
		{
			if (AWormVoxelWorld* VoxelWorld = *It)
			{
				if (!VoxelWorld->IsSimulationSettled())
				{
					bAllSettled = false;
					if (!UnsettledNames.IsEmpty())
					{
						UnsettledNames += TEXT(", ");
					}
					UnsettledNames += VoxelWorld->GetName();
				}
			}
		}
	}

	const bool bHardTimeout = (TimeInState >= 10.0f);
	if (bHardTimeout && !bAllSettled)
	{
		UE_LOG(LogTemp, Warning, TEXT("PostActionResolve: 10s Hard-Timeout erreicht! Unsettled blockers: [%s] — erzwinge TurnEnd"),
			*UnsettledNames);
	}

	if ((bAllSettled && TimeInState >= 0.25f) || bHardTimeout)
	{
		bResolveComplete = true;

		if (AWormGameMode* GM = Cast<AWormGameMode>(Machine->GetOwner()))
		{
			GM->AdvanceToTurnEnd();
			GM->StartNextTurn();
		}
		else if (UWormTurnStateBase* TurnEndState = Machine->FindStateByTag(Worms_Turn_TurnEnd))
		{
			Machine->TransitionState(TurnEndState);
		}
	}
}

void UWormTurnStatePostActionResolve::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}