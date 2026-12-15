// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Blueprint/UserWidget.h"

class UUserWidget;

/**
 * Hilfsklasse für die Emulation von echten Tasten- und Maus-Signalen in UE5 Automation Tests.
 * Erlaubt es, Events direkt über FSlateApplication::Get() zu injizieren.
 */
class FWormInputEmulator
{
public:
	// Tastatur-Events
	static void PressKey(FKey Key, float HoldDuration = 0.1f);
	static void ReleaseKey(FKey Key);
	static void TypeText(const FString& Text);

	// Maus-Events
	static void MoveMouseTo(float X, float Y);
	static void ClickMouseButton(EKeys ButtonKey, float X = -1.0f, float Y = -1.0f);
	static void PressAndHoldMouseButton(EKeys ButtonKey, float Duration, float X = -1.0f, float Y = -1.0f);

	// Fokus-Verwaltung
	static void SetFocusToGameViewport();
	static void SetFocusToWidget(UUserWidget* Widget);

	// Utility für Tests
	static void WaitAndTick(float Duration);

private:
	static void InjectKeyEvent(FKey Key, bool bIsPressed);
};