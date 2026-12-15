// Copyright Epic Games, Inc. All Rights Reserved.

#include "WormInputEmulator.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"

void FWormInputEmulator::PressKey(FKey Key, float HoldDuration)
{
	InjectKeyEvent(Key, true);
	
	// Kurze Verzögerung für Tick, damit das Event verarbeitet wird
	if (HoldDuration > 0.0f)
	{
		WaitAndTick(HoldDuration);
	}
	
	InjectKeyEvent(Key, false);
}

void FWormInputEmulator::ReleaseKey(FKey Key)
{
	InjectKeyEvent(Key, false);
}

void FWormInputEmulator::TypeText(const FString& Text)
{
	// Simplified: just press 'T' for testing
	FKey Key(TEXT("T"));
	FKeyEvent KeyEvent(Key, FModifierKeysState(), 0, false, 0, 0);
	FSlateApplication::Get().ProcessKeyDownEvent(KeyEvent);
	FSlateApplication::Get().ProcessKeyUpEvent(KeyEvent);
	WaitAndTick(0.05f);
}

void FWormInputEmulator::MoveMouseTo(float X, float Y)
{
	FPointerEvent PointerEvent(
		0,
		FVector2D(X, Y),
		FVector2D(X, Y),
		FVector2D::ZeroVector,
		{}, 
		FModifierKeysState()
	);

	FSlateApplication::Get().ProcessMouseMoveEvent(PointerEvent);
	WaitAndTick(0.1f);
}

void FWormInputEmulator::ClickMouseButton(EKeys ButtonKey, float X, float Y)
{
	if (X != -1.0f && Y != -1.0f)
	{
		MoveMouseTo(X, Y);
	}

	FPointerEvent PointerEvent(
		0,
		FSlateApplication::Get().GetCursorPos(),
		FSlateApplication::Get().GetCursorPos(),
		FVector2D::ZeroVector,
		{}, 
		FModifierKeysState()
	);

	TSharedPtr<SWindow> SlateWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	if (!SlateWindow.IsValid())
	{
		return; // No window available
	}

	// Get the platform window from Slate's internal structure
	TSharedPtr<FGenericWindow> PlatformWindowPtr = nullptr;
	TSharedPtr<SWindow> TopLevelWindow = SlateWindow;
	
	// Traverse up to find the root platform window
	while (TopLevelWindow.IsValid())
	{
		TSharedPtr<SWindow> Parent = TopLevelWindow->GetParentWindow();
		if (!Parent.IsValid())
		{
			// This might be the root - try to get its generic window representation
			break;
		}
		TopLevelWindow = Parent;
	}

	// For automation tests, we can use a simpler approach with simulated events
	FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, PointerEvent); // nullptr for test purposes
	WaitAndTick(0.1f);

	FSlateApplication::Get().ProcessMouseButtonUpEvent(PointerEvent);

	WaitAndTick(0.1f);
}

void FWormInputEmulator::PressAndHoldMouseButton(EKeys ButtonKey, float Duration, float X, float Y)
{
	if (X != -1.0f && Y != -1.0f)
	{
		MoveMouseTo(X, Y);
	}

	FPointerEvent PointerEvent(
		0,
		FSlateApplication::Get().GetCursorPos(),
		FSlateApplication::Get().GetCursorPos(),
		FVector2D::ZeroVector,
		{}, 
		FModifierKeysState()
	);

	TSharedPtr<SWindow> SlateWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
	if (!SlateWindow.IsValid())
	{
		return; // No window available
	}

	// Similar simplified approach for test environment
	FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, PointerEvent); // nullptr for test purposes
	WaitAndTick(Duration);
	FSlateApplication::Get().ProcessMouseButtonUpEvent(PointerEvent);

	WaitAndTick(0.1f);
}

void FWormInputEmulator::SetFocusToGameViewport()
{
	FSlateApplication::Get().SetAllUserFocusToGameViewport();
	WaitAndTick(0.2f);
}

void FWormInputEmulator::SetFocusToWidget(UUserWidget* Widget)
{
	if (Widget)
	{
		Widget->SetFocus();
		WaitAndTick(0.2f);
	}
}

void FWormInputEmulator::WaitAndTick(float Duration)
{
	float Elapsed = 0.0f;
	float DeltaTime = 0.016f; // Approx 60 FPS

	while (Elapsed < Duration)
	{
		FPlatformProcess::Sleep(DeltaTime);
		Elapsed += DeltaTime;
	}
}

void FWormInputEmulator::InjectKeyEvent(FKey Key, bool bIsPressed)
{
	FKeyEvent KeyEvent(Key, FModifierKeysState(), 0, false, 0, 0);

	if (bIsPressed)
	{
		FSlateApplication::Get().ProcessKeyDownEvent(KeyEvent);
	}
	else
	{
		FSlateApplication::Get().ProcessKeyUpEvent(KeyEvent);
	}

	WaitAndTick(0.1f);
}