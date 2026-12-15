// Copyright Epic Games, Inc. All Rights Reserved.

#include "WormTestStatusBanner.h"
#include "Components/TextBlock.h"

void UWormTestStatusBanner::NativeConstruct()
{
	Super::NativeConstruct();
}

void UWormTestStatusBanner::UpdateStatus(const FString& TestName, const FString& Action, const FString& Result)
{
	if (TestNameText)
	{
		TestNameText->SetText(FText::FromString(TestName));
	}

	if (ActionText)
	{
		ActionText->SetText(FText::FromString(Action));
	}

	if (ResultText)
	{
		ResultText->SetText(FText::FromString(Result));
	}
}