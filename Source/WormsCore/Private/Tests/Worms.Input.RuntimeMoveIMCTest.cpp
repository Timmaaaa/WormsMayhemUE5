#include "Misc/AutomationTest.h"
#include "Movement/WormCharacter.h"
#include "Movement/WormInputConfig.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "EnhancedActionKeyMapping.h"

#if !UE_BUILD_SHIPPING

namespace
{
	bool HasSwizzleYXZ(const FEnhancedActionKeyMapping& Mapping)
	{
		for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
		{
			if (const UInputModifierSwizzleAxis* Swizzle = Cast<UInputModifierSwizzleAxis>(Modifier))
			{
				return Swizzle->Order == EInputAxisSwizzle::YXZ;
			}
		}
		return false;
	}

	bool HasNegate(const FEnhancedActionKeyMapping& Mapping)
	{
		for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
		{
			if (Cast<UInputModifierNegate>(Modifier) != nullptr)
			{
				return true;
			}
		}
		return false;
	}
}

// Verifiziert, dass EnsureRuntimeMoveIMC() einen transienten IMC mit
// WASD-Mapping + Swizzle YXZ / Negate-Moddifiern + Mouse2D->Look herstellt —
// die autoritative Input-Quelle (Safety-Net), unabhaengig von (korrupten)
// Asset-IMCs. Stand: 4b1bc6c "WORKING WASD" wiederhergestellt.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormRuntimeMoveIMCTest,
	"Worms.Input.RuntimeMoveIMC",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormRuntimeMoveIMCTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormCharacter* Worm = TestWorld->SpawnActor<AWormCharacter>();
	if (!TestTrue(TEXT("Wurm gespawnt"), Worm != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Test-InputConfig mit Axis2D-MoveAction + Axis2D-LookAction (Runtime-IMC
	// mappt Mouse2D->LookAction wie in 4b1bc6c).
	UWormInputConfig* TestConfig = NewObject<UWormInputConfig>(Worm);
	UInputAction* MoveAction = NewObject<UInputAction>(Worm);
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	UInputAction* LookAction = NewObject<UInputAction>(Worm);
	LookAction->ValueType = EInputActionValueType::Axis2D;
	TestConfig->MoveAction = MoveAction;
	TestConfig->LookAction = LookAction;
	Worm->InputConfig = TestConfig;

	UInputMappingContext* RuntimeIMC = Worm->EnsureRuntimeMoveIMC();
	if (!TestTrue(TEXT("EnsureRuntimeMoveIMC liefert IMC"), RuntimeIMC != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	TestTrue(TEXT("IsMoveIMCSanitized nach Erstellung"), Worm->IsMoveIMCSanitized(RuntimeIMC));

	// WASD-Keys mit korrekten Moddifiern pruefen.
	int32 NumW = 0, NumA = 0, NumS = 0, NumD = 0;
	bool bWSwizzle = false, bSSwizzleNegate = false, bANegate = false, bDPlain = true;
	for (const FEnhancedActionKeyMapping& Mapping : RuntimeIMC->GetMappings())
	{
		if (Mapping.Action != MoveAction)
		{
			continue;
		}
		if (Mapping.Key == EKeys::W)
		{
			++NumW;
			bWSwizzle = HasSwizzleYXZ(Mapping);
		}
		else if (Mapping.Key == EKeys::A)
		{
			++NumA;
			bANegate = HasNegate(Mapping);
		}
		else if (Mapping.Key == EKeys::S)
		{
			++NumS;
			bSSwizzleNegate = HasSwizzleYXZ(Mapping) && HasNegate(Mapping);
		}
		else if (Mapping.Key == EKeys::D)
		{
			++NumD;
			bDPlain = !HasSwizzleYXZ(Mapping) && !HasNegate(Mapping);
		}
	}

	TestEqual(TEXT("W gemappt"), NumW, 1);
	TestEqual(TEXT("A gemappt"), NumA, 1);
	TestEqual(TEXT("S gemappt"), NumS, 1);
	TestEqual(TEXT("D gemappt"), NumD, 1);
	TestTrue(TEXT("W hat Swizzle YXZ"), bWSwizzle);
	TestTrue(TEXT("S hat Swizzle YXZ + Negate"), bSSwizzleNegate);
	TestTrue(TEXT("A hat Negate"), bANegate);
	TestTrue(TEXT("D ist plain (kein Modifier)"), bDPlain);

	// Mouse2D -> LookAction Mapping (Maus-Aim, Stand 4b1bc6c).
	bool bLookMapped = false;
	for (const FEnhancedActionKeyMapping& Mapping : RuntimeIMC->GetMappings())
	{
		if (Mapping.Action == LookAction && Mapping.Key == EKeys::Mouse2D)
		{
			bLookMapped = true;
			break;
		}
	}
	TestTrue(TEXT("Mouse2D -> LookAction gemappt"), bLookMapped);

	// Idempotenz: zweiter Aufruf liefert denselben IMC (kein Leak/Doppel-Mapping).
	UInputMappingContext* SecondIMC = Worm->EnsureRuntimeMoveIMC();
	TestTrue(TEXT("EnsureRuntimeMoveIMC idempotent"), SecondIMC == RuntimeIMC);

	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING