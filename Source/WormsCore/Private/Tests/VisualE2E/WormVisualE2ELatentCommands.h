// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

/**
 * Latent Automation Commands für visuelle E2E-Tests.
 * Erlaubt mehrstufige Testabläufe mit echten gerenderten Frames,
 * Input-Verzögerungen und Bedingungs-Checks.
 */

// ============================================================================
// Latent Command: Warte auf Bedingung mit Timeout
// ============================================================================

class FWormVisualE2ELatentCommand : public IAutomationLatentCommand
{
public:
	FWormVisualE2ELatentCommand(
		const TFunction<bool()>& InCondition,
		float InTimeout = 5.0f,
		const FString& InDescription = TEXT("Bedingung"));

	virtual bool Update() override;
	FString GetDescription() const;

private:
	TFunction<bool()> Condition;
	float Timeout;
	FString Description;
	float ElapsedTime;
};

// ============================================================================
// Latent Command: Führe Input-Sequenz mit Verzögerung zwischen Tasten aus
// ============================================================================

class FWormVisualE2EInputSequenceCommand : public IAutomationLatentCommand
{
public:
	FWormVisualE2EInputSequenceCommand(
		const TArray<TPair<FKey, float>>& InSteps,
		float InStepDelay = 0.25f);

	virtual bool Update() override;

private:
	TArray<TPair<FKey, float>> Steps;
	float StepDelay;
	int32 CurrentStep;
	float StepTimer;
};

// ============================================================================
// Latent Command: Warte auf eine Anzahl Frames (für UI-Animationen)
// ============================================================================

class FWormVisualE2EWaitFramesCommand : public IAutomationLatentCommand
{
public:
	explicit FWormVisualE2EWaitFramesCommand(int32 InFrameCount);

	virtual bool Update() override;

private:
	int32 FrameCount;
	int32 CurrentFrame;
};

// ============================================================================
// Makros für einfache Latent-Command-Tests
// ============================================================================

#define ADD_LATENT_WAIT_FOR_CONDITION(Condition, Timeout, Description) \
	AddLatentCommand(new FWormVisualE2ELatentCommand(Condition, Timeout, Description))

#define ADD_LATENT_INPUT_SEQUENCE(Steps, StepDelay) \
	AddLatentCommand(new FWormVisualE2EInputSequenceCommand(Steps, StepDelay))

#define ADD_LATENT_WAIT_FRAMES(FrameCount) \
	AddLatentCommand(new FWormVisualE2EWaitFramesCommand(FrameCount))