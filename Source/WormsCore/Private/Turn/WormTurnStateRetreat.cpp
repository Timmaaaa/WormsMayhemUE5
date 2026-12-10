#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"
#include "Turn/WormSchemeAsset.h"
#include "GameMode/WormGameMode.h"
#include "WormsCoreTags.h"

UWormTurnStateRetreat::UWormTurnStateRetreat()
{
	PhaseTag = Worms_Turn_Retreat;
}

void UWormTurnStateRetreat::OnEnterState(UWormTurnStateMachine* Machine)
{
	Super::OnEnterState(Machine);
	PhaseTag = Worms_Turn_Retreat;
	TimeInState = 0.0f;
}

void UWormTurnStateRetreat::TickState(UWormTurnStateMachine* Machine, float DeltaTime)
{
	Super::TickState(Machine, DeltaTime);
	TimeInState += DeltaTime;

	float RetreatDuration = 5.0f;
	if (Machine)
	{
		if (const AWormGameMode* GM = Cast<AWormGameMode>(Machine->GetOwner()))
		{
			if (GM->ActiveScheme && GM->ActiveScheme->RetreatTimeSeconds > 0.0f && GM->ActiveScheme->RetreatTimeSeconds <= 15.0f)
			{
				RetreatDuration = GM->ActiveScheme->RetreatTimeSeconds;
			}
		}
	}

	if (TimeInState >= RetreatDuration && Machine)
	{
		if (UWormTurnStateBase* ResolveState = Machine->FindStateByTag(Worms_Turn_PostActionResolve))
		{
			Machine->TransitionState(ResolveState);
		}
	}
}

void UWormTurnStateRetreat::OnExitState(UWormTurnStateMachine* Machine)
{
	Super::OnExitState(Machine);
}