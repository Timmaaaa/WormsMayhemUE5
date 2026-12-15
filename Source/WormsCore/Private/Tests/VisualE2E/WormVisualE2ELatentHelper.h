// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/VisualE2E/WormInputEmulator.h"
#include "Tests/VisualE2E/WormTestStatusBanner.h"

/**
 * Latent-Command-Hilfsklasse für visuelle E2E-Tests mit gerenderten Frames.
 * Erlaubt mehrstufige Testabläufe mit Tasten-/Maus-Events und sichtbarem Status-Banner.
 */
class FWormVisualE2ELatentHelper
{
public:
	/**
	 * Führt eine Sequenz von Input-Events mit Verzögerungen aus.
	 * @param Test Der AutomationTest zum Setzen von Result-Flags.
	 * @param TestName Name des Tests für das Status-Banner.
	 * @param Steps Array von Schritten (jeder Schritt: Taste/Maus + Verzögerung).
	 */
	static void ExecuteInputSequence(
		FAutomationTestBase& Test,
		const FString& TestName,
		const TArray<TPair<FKey, float>>& Steps)
	{
		FWormInputEmulator::SetFocusToGameViewport();

		for (const auto& Step : Steps)
		{
			FKey Key = Step.Key;
			float Delay = Step.Value;

			FWormInputEmulator::PressKey(Key, Delay);
			FWormInputEmulator::WaitAndTick(Delay);
		}
	}

	/**
	 * Führt eine Mouse-Klick-Sequenz aus.
	 */
	static void ExecuteMouseSequence(
		FAutomationTestBase& Test,
		const FString& TestName,
		const TArray<TTuple<float, float, float>>& Clicks) // X, Y, HoldDuration
	{
		FWormInputEmulator::SetFocusToGameViewport();

		for (const auto& Click : Clicks)
		{
			float X = Get<0>(Click);
			float Y = Get<1>(Click);
			float Duration = Get<2>(Click);

			FWormInputEmulator::ClickMouseButton(EKeys::LeftMouseButton, X, Y);
			FWormInputEmulator::WaitAndTick(Duration);
		}
	}
};

// Makro für einfache Latent-Command-Tests mit Input-Sequenz
#define IMPLEMENT_LATENT_INPUT_TEST(TestName, TestPath, Flags, SequenceLambda) \
	IMPLEMENT_COMPLEX_AUTOMATION_TEST(FWorm##TestName, TestPath, Flags, \
	[]{ \
		SequenceLambda(); \
	})