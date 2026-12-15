// Copyright Epic Games, Inc. All Rights Reserved.

#include "Tests/VisualE2E/WormVisualE2ELatentCommands.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "Engine/Engine.h"
#include "TimerManager.h"

#if !UE_BUILD_SHIPPING

// ============================================================================
// Latent Command: Warte auf Bedingung (z.B. Widget vorhanden, Match gestartet)
// ============================================================================

FWormVisualE2ELatentCommand::FWormVisualE2ELatentCommand(
	const TFunction<bool()>& InCondition,
	float InTimeout,
	const FString& InDescription)
	: Condition(InCondition)
	, Timeout(InTimeout)
	, Description(InDescription)
	, ElapsedTime(0.0f)
{
}

bool FWormVisualE2ELatentCommand::Update()
{
	if (Condition())
	{
		return true; // Bedingung erfüllt, Test kann weiter
	}

	ElapsedTime += FApp::GetDeltaTime();

	if (ElapsedTime >= Timeout)
	{
		// Timeout erreicht — Test wird fehlschlagen mit Description
		return true; // Beende trotzdem, Test prüft Bedingung selbst
	}

	return false; // Noch nicht fertig, weiter ticken
}

FString FWormVisualE2ELatentCommand::GetDescription() const
{
	return FString::Printf(TEXT("Warte auf: %s (%.1fs/%.1fs)"),
		*Description, ElapsedTime, Timeout);
}

// ============================================================================
// Latent Command: Führe Input-Sequenz aus mit Verzögerung
// ============================================================================

FWormVisualE2EInputSequenceCommand::FWormVisualE2EInputSequenceCommand(
	const TArray<TPair<FKey, float>>& InSteps,
	float InStepDelay)
	: Steps(InSteps)
	, StepDelay(InStepDelay)
	, CurrentStep(0)
	, StepTimer(0.0f)
{
}

bool FWormVisualE2EInputSequenceCommand::Update()
{
	if (CurrentStep >= Steps.Num())
	{
		return true; // Alle Schritte erledigt
	}

	StepTimer += FApp::GetDeltaTime();

	if (StepTimer >= StepDelay)
	{
		// Führe nächsten Schritt aus
		const auto& Step = Steps[CurrentStep];
		FWormInputEmulator::PressKey(Step.Key, Step.Value);
		
		CurrentStep++;
		StepTimer = 0.0f;
	}

	return false; // Weiter ticken bis alle Schritte erledigt
}

// ============================================================================
// Latent Command: Warte auf Frame (für Camera-Fades, UI-Animationen)
// ============================================================================

FWormVisualE2EWaitFramesCommand::FWormVisualE2EWaitFramesCommand(int32 InFrameCount)
	: FrameCount(InFrameCount)
	, CurrentFrame(0)
{
}

bool FWormVisualE2EWaitFramesCommand::Update()
{
	CurrentFrame++;
	return CurrentFrame >= FrameCount;
}

#endif // !UE_BUILD_SHIPPING