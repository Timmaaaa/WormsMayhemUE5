#include "Movement/WormCharacter.h"
#include "Movement/WormMovementComponent.h"
#include "Movement/WormRopeComponent.h"
#include "Movement/WormInputConfig.h"
#include "Weapons/WormWeaponToolBase.h"
#include "Weapons/WormBallisticsComponent.h"
#include "GameMode/WormGameMode.h"
#include "Settings/WormSettingsSubsystem.h"
#include "BugReport/WormBugReportSubsystem.h"
#include "Progression/WormPerkAsset.h"
#include "Engine/GameInstance.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateBase.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "InputCoreTypes.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"

AWormCharacter::AWormCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UWormMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	RopeComponent = CreateDefaultSubobject<UWormRopeComponent>(TEXT("RopeComponent"));

	// P5.5 Fix: MaxWalkSpeed sicherstellen (Default 600 cm/s, wir wollen min. 400).
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = 450.0f;
		MoveComp->DefaultLandMovementMode = MOVE_Walking;
		MoveComp->GravityScale = 1.0f;
		MoveComp->JumpZVelocity = 500.0f;
		MoveComp->MaxStepHeight = 45.0f;
		MoveComp->SetWalkableFloorAngle(50.0f);
	}

	bUseControllerRotationYaw = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(false);
	CameraBoom->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
	CameraBoom->TargetArmLength = 500.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->ProbeSize = 34.0f;

	AimCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("AimCamera"));
	AimCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	AimCamera->SetFieldOfView(90.0f);

	// P5.1: Ballistics-Komponente fuer Trajectory-Preview.
	BallisticsComponent = CreateDefaultSubobject<UWormBallisticsComponent>(TEXT("BallisticsComponent"));

	// P5.1: Greybox-Meshes (sichtbare Kapsel + Richtungs-Zylinder).
	// Engine-5.8 BasicShapes enthalten keine Capsule: Cube 100x100x200 als Kapsel-Proxy.
	GreyboxMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxMesh"));
	GreyboxMesh->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CapsuleMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CapsuleMesh.Succeeded())
	{
		GreyboxMesh->SetStaticMesh(CapsuleMesh.Object);
		GreyboxMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.6f));
	}

	GreyboxNose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxNose"));
	GreyboxNose->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		GreyboxNose->SetStaticMesh(CylinderMesh.Object);
		GreyboxNose->SetRelativeLocation(FVector(50.0f, 0.0f, 0.0f));
		GreyboxNose->SetRelativeScale3D(FVector(0.3f, 0.3f, 1.0f));
		GreyboxNose->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}
}

void AWormCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Safety-Unstuck: Falls Kapsel im Voxel-Terrain steckt, schrittweise nach oben schieben.
	if (UWorld* World = GetWorld())
	{
		if (const UCapsuleComponent* Capsule = GetCapsuleComponent())
		{
			const FCollisionShape Shape = FCollisionShape::MakeCapsule(
				Capsule->GetScaledCapsuleRadius(),
				Capsule->GetScaledCapsuleHalfHeight());
			FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WormUnstuck), false, this);
			for (int32 Step = 0; Step < 8; ++Step)
			{
				if (!World->OverlapBlockingTestByChannel(GetActorLocation(), FQuat::Identity, ECC_Pawn, Shape, QueryParams))
				{
					break;
				}
				AddActorWorldOffset(FVector(0.0f, 0.0f, 25.0f), false, nullptr, ETeleportType::TeleportPhysics);
			}
		}

		// Sicherstellen, dass jeder Wurm eine Standardwaffe ausgeruestet hat.
		if (WeaponInventory.IsEmpty() || !SelectedWeapon)
		{
			UClass* WeaponClassToSpawn = DefaultWeaponClass ? DefaultWeaponClass.Get() : AWormWeaponToolBase::StaticClass();
			if (AWormWeaponToolBase* SpawnedWeapon = World->SpawnActor<AWormWeaponToolBase>(WeaponClassToSpawn))
			{
				WeaponInventory.Add(SpawnedWeapon);
				EquipWeapon(SpawnedWeapon);
				SelectedWeapon = SpawnedWeapon;
				SpawnedWeapon->SetSelected(true);
			}
		}
	}
}

void AWormCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	// Paket C: Input-Gating an die aktuelle Turn-Phase koppeln.
	RefreshTurnInputGating();

	// P5.3: 2D-Plane-Lock — Y auf PlaneY clamen, Velocity.Y nullen.
	if (b2DModeEnabled)
	{
		FVector Loc = GetActorLocation();
		if (!FMath::IsNearlyEqual(Loc.Y, PlaneY))
		{
			Loc.Y = PlaneY;
			SetActorLocation(Loc, false);
		}

		if (MoveComp->Velocity.Y != 0.0f)
		{
			FVector Vel = MoveComp->Velocity;
			Vel.Y = 0.0f;
			MoveComp->Velocity = Vel;
		}

		// P5.3: Backflip-Rotation antreiben (360° Pitch über X-Achse).
		if (bBackflipping)
		{
			BackflipRotation += 720.0f * DeltaTime;
			if (BackflipRotation >= 360.0f)
			{
				bBackflipping = false;
				BackflipRotation = 0.0f;
				// Rotation auf Ausgangswert zurücksetzen.
				FRotator ResetRot = GetActorRotation();
				ResetRot.Pitch -= 360.0f;
				SetActorRotation(ResetRot);
			}
			else
			{
				FRotator CurrentRot = GetActorRotation();
				CurrentRot.Pitch += 720.0f * DeltaTime;
				SetActorRotation(CurrentRot);
			}
		}
	}

	// Paket C: Schusskraft waehrend Aufladung hochziehen (0.1 -> 1.0).
	if (bChargingFire)
	{
		CurrentChargePower = FMath::Clamp(CurrentChargePower + ChargeRate * DeltaTime, 0.1f, 1.0f);

		// Paket E: HUD-Hook bei Charge-Änderung (Dedupe ueber LastChargePower).
		if (!FMath::IsNearlyEqual(CurrentChargePower, LastChargePower))
		{
			LastChargePower = CurrentChargePower;
			OnChargePowerChangedNative(CurrentChargePower);
		}
	}

	if (CameraBoom)
	{
		const float TargetArmLength = bAimMode ? 350.0f : 700.0f;
		CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArmLength, DeltaTime, 8.0f);

		if (AimCamera)
		{
			const float TargetFOV = bAimMode ? 60.0f : 90.0f;
			AimCamera->SetFieldOfView(FMath::FInterpTo(AimCamera->FieldOfView, TargetFOV, DeltaTime, 8.0f));
		}
	}

	if (bAimMode)
	{
		UpdateAimTrajectoryPreview();
	}

	// Out-of-bounds: Worm dropped below kill plane; eliminate immediately.
	if (GetActorLocation().Z < KillZ)
	{
		Health = 0.0f;
		Die(this);
		return;
	}

	switch (MoveComp->MovementMode)
	{
	case MOVE_Falling:
		if (!bFalling)
		{
			bFalling = true;
			bIsFalling = true;
			FallStartZ = GetActorLocation().Z;
			LastFallZ = FallStartZ;
			PeakFallSpeed = 0.0f;
		}
		LastFallZ = GetActorLocation().Z;
		PeakFallSpeed = FMath::Max(PeakFallSpeed, -MoveComp->Velocity.Z);
		break;

	case MOVE_Walking:
	case MOVE_NavWalking:
	case MOVE_Swimming:
		if (bFalling)
		{
			ProcessFallDamage();
			bFalling = false;
			bIsFalling = false;
			bIsKnockedBack = false;
		}
		break;

	default:
		break;
	}
}

void AWormCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInput && InputConfig)
	{
		if (InputConfig->MoveAction)
		{
			EnhancedInput->BindAction(InputConfig->MoveAction, ETriggerEvent::Triggered, this, &AWormCharacter::HandleMove);
		}
		if (InputConfig->LookAction)
		{
			EnhancedInput->BindAction(InputConfig->LookAction, ETriggerEvent::Triggered, this, &AWormCharacter::HandleLook);
		}
		if (InputConfig->JumpAction)
		{
			EnhancedInput->BindAction(InputConfig->JumpAction, ETriggerEvent::Started, this, &AWormCharacter::HandleJump);
		}
		if (InputConfig->AimToggleAction)
		{
			EnhancedInput->BindAction(InputConfig->AimToggleAction, ETriggerEvent::Started, this, &AWormCharacter::HandleAimToggle);
		}
		if (InputConfig->WeaponCycleAction)
		{
			EnhancedInput->BindAction(InputConfig->WeaponCycleAction, ETriggerEvent::Started, this, &AWormCharacter::HandleWeaponCycle);
		}
		if (InputConfig->ChargeFireAction)
		{
			EnhancedInput->BindAction(InputConfig->ChargeFireAction, ETriggerEvent::Started, this, &AWormCharacter::HandleChargeFireStarted);
			EnhancedInput->BindAction(InputConfig->ChargeFireAction, ETriggerEvent::Completed, this, &AWormCharacter::HandleChargeFireCompleted);
		}
		if (InputConfig->FireRopeAction)
		{
			EnhancedInput->BindAction(InputConfig->FireRopeAction, ETriggerEvent::Started, this, &AWormCharacter::HandleFireRope);
		}
		if (InputConfig->RopeLengthAdjustAction)
		{
			EnhancedInput->BindAction(InputConfig->RopeLengthAdjustAction, ETriggerEvent::Triggered, this, &AWormCharacter::HandleRopeLengthAdjust);
		}
		if (InputConfig->DetachRopeAction)
		{
			EnhancedInput->BindAction(InputConfig->DetachRopeAction, ETriggerEvent::Started, this, &AWormCharacter::HandleDetachRope);
		}
		if (InputConfig->JetpackAction)
		{
			EnhancedInput->BindAction(InputConfig->JetpackAction, ETriggerEvent::Started, this, &AWormCharacter::HandleJetpack);
		}
		if (InputConfig->ParachuteAction)
		{
			EnhancedInput->BindAction(InputConfig->ParachuteAction, ETriggerEvent::Started, this, &AWormCharacter::HandleParachute);
		}
		if (InputConfig->SkipTurnAction)
		{
			EnhancedInput->BindAction(InputConfig->SkipTurnAction, ETriggerEvent::Started, this, &AWormCharacter::HandleSkipTurn);
		}

		// P1.4: F12 Bug-Report-Trigger (unabhaengig vom InputConfig).
		PlayerInputComponent->BindKey(EKeys::F12, IE_Pressed, this, &AWormCharacter::HandleBugReport);
		return;
	}

	// Fallback ohne Enhanced Input / Konfiguration: alter Legacy-Pfad (Nur Aim-Toggle)
	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AWormCharacter::ToggleAimMode);
		PlayerInputComponent->BindKey(EKeys::F12, IE_Pressed, this, &AWormCharacter::HandleBugReport);
	}
}

void AWormCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// P5.1: Fallback-Load von DA_WormInputConfig, falls keine Config gesetzt ist.
	// Erlaubt Steuerung ohne Blueprint-Subclass.
	if (!InputConfig)
	{
		UWormInputConfig* LoadedConfig = Cast<UWormInputConfig>(
			StaticLoadObject(UWormInputConfig::StaticClass(), nullptr, TEXT("/Game/Input/DA_WormInputConfig.DA_WormInputConfig")));
		if (LoadedConfig)
		{
			InputConfig = LoadedConfig;
			UE_LOG(LogTemp, Log, TEXT("AWormCharacter: Loaded fallback DA_WormInputConfig from /Game/Input/"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("AWormCharacter: No InputConfig set and fallback /Game/Input/DA_WormInputConfig not found."));
		}
	}
}

void AWormCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// Sicherstellen, dass IMC_WormDefault nach Level-Wechsel / Possess auf dem LocalPlayer aktiv ist.
	ApplyInputMappingContexts(true);
	RefreshTurnInputGating();
}

void AWormCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// Hot-Seat: Mapping-Kontexte des neuen Controllers setzen.
	CachedGameMode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
	if (CachedGameMode.IsValid())
	{
		CachedTurnStateMachine = CachedGameMode->FindComponentByClass<UWormTurnStateMachine>();
	}

	// P5.5 Fix: Input-Gating sofort initialisieren, damit HandleMove nicht blockiert wird.
	RefreshTurnInputGating();

	// Waffen-Defaults: erst wenn kein Inventory konfiguriert ist.
	if (WeaponInventory.IsEmpty() && DefaultWeaponClass && !HasActorBegunPlay())
	{
		AWormWeaponToolBase* SpawnedWeapon = GetWorld()->SpawnActor<AWormWeaponToolBase>(DefaultWeaponClass);
		if (SpawnedWeapon)
		{
			WeaponInventory.Add(SpawnedWeapon);
			EquipWeapon(SpawnedWeapon);
			SelectedWeapon = SpawnedWeapon;
			SpawnedWeapon->SetSelected(true);
		}
	}

	ApplyInputMappingContexts(true);

	// P1.3: Settings-Subsystem registrieren (Sensitivitaets-Propagation).
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWormSettingsSubsystem* Settings = GI->GetSubsystem<UWormSettingsSubsystem>())
		{
			Settings->RegisterCharacter(this);
		}
	}
}

void AWormCharacter::UnPossessed()
{
	Super::UnPossessed();

	// Hot-Seat: Kontexte symmetrisch entfernen; Gating zuruecksetzen.
	ApplyInputMappingContexts(false);

	// P1.3: Settings-Subsystem-Deregistrierung.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWormSettingsSubsystem* Settings = GI->GetSubsystem<UWormSettingsSubsystem>())
		{
			Settings->UnregisterCharacter(this);
		}
	}

	CachedGameMode.Reset();
	CachedTurnStateMachine.Reset();
	SetTurnInputEnabled(false, false);
}

void AWormCharacter::ApplyInputMappingContexts(bool bAttach)
{
	if (!InputConfig)
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	TArray<UInputMappingContext*> CandidateContexts;
	if (InputConfig->DefaultMappingContext)
	{
		CandidateContexts.Add(InputConfig->DefaultMappingContext);
	}
	if (InputConfig->AimMappingContext)
	{
		CandidateContexts.Add(InputConfig->AimMappingContext);
	}
	if (InputConfig->NinjaRopeMappingContext)
	{
		CandidateContexts.Add(InputConfig->NinjaRopeMappingContext);
	}

	if (bAttach)
	{
		ActiveMappingContexts.Reset();
		for (const UInputMappingContext* Context : CandidateContexts)
		{
			Subsystem->AddMappingContext(Context, 0);
			ActiveMappingContexts.Add(const_cast<UInputMappingContext*>(Context));
		}
		bMappingContextsAttached = true;
	}
	else if (bMappingContextsAttached)
	{
		for (const UInputMappingContext* Context : ActiveMappingContexts)
		{
			Subsystem->RemoveMappingContext(Context);
		}
		ActiveMappingContexts.Reset();
		bMappingContextsAttached = false;
	}
}

void AWormCharacter::SetTurnInputEnabled(bool bInFull, bool bInMovementOnly)
{
	bFullInputEnabled = bInFull;
	bMovementInputEnabled = bInMovementOnly || bInFull;

	if (!bFullInputEnabled && bChargingFire)
	{
		// Phase gewechselt waehrend Aufladung: Schuss abbruch, Kraft zuruecksetzen.
		bChargingFire = false;
		CurrentChargePower = 1.0f;
	}
}

bool AWormCharacter::IsActionAllowed(bool bRequiresFullInput) const
{
	if (bRequiresFullInput)
	{
		return bFullInputEnabled;
	}
	return bMovementInputEnabled;
}

void AWormCharacter::HandleMove(const FInputActionValue& Value)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		if (MoveComp->MovementMode == MOVE_None)
		{
			MoveComp->SetMovementMode(MOVE_Walking);
		}
		if (MoveComp->MaxWalkSpeed < 400.0f)
		{
			MoveComp->MaxWalkSpeed = 400.0f;
		}
	}

	if (!IsActionAllowed(false))
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			const FString PhaseStr = CachedTurnStateMachine.IsValid()
				? CachedTurnStateMachine->GetCurrentPhaseTag().ToString()
				: TEXT("NoStateMachine");
			const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
			UE_LOG(LogTemp, Warning, TEXT("AWormCharacter: HandleMove blocked — Phase=%s, bMove=%d, bFull=%d, Controller=%s, InputConfig=%d, IMC=%d, MoveMode=%d, MaxWalk=%.0f"),
				*PhaseStr, bMovementInputEnabled ? 1 : 0, bFullInputEnabled ? 1 : 0,
				Controller ? *Controller->GetName() : TEXT("None"),
				InputConfig ? 1 : 0, bMappingContextsAttached ? 1 : 0,
				MoveComp ? static_cast<int32>(MoveComp->MovementMode.GetValue()) : -1,
				MoveComp ? MoveComp->MaxWalkSpeed : 0.0f);
			bWarned = true;
		}
		return;
	}

	FVector2D MoveAxis = Value.Get<FVector2D>();
	if (MoveAxis.IsNearlyZero())
	{
		const float Axis1D = Value.Get<float>();
		if (!FMath::IsNearlyZero(Axis1D))
		{
			MoveAxis.Y = Axis1D;
		}
		else
		{
			static bool bWarnedZero = false;
			if (!bWarnedZero)
			{
				UE_LOG(LogTemp, Warning, TEXT("AWormCharacter: HandleMove received zero input vector"));
				bWarnedZero = true;
			}
			return;
		}
	}

	if (b2DModeEnabled)
	{
		AddMovementInput(FVector::ForwardVector, MoveAxis.X);
		return;
	}

	// Horizontale Vorwaerts-/Rechts-Vektoren aus ControlRotation (Fallback auf Actor-Vektoren).
	FVector ForwardDir = GetActorForwardVector();
	FVector RightDir = GetActorRightVector();
	if (Controller)
	{
		const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
		ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	}
	else
	{
		ForwardDir.Z = 0.0f;
		ForwardDir.Normalize();
		RightDir.Z = 0.0f;
		RightDir.Normalize();
	}

	AddMovementInput(ForwardDir, MoveAxis.Y);
	AddMovementInput(RightDir, MoveAxis.X);
}

void AWormCharacter::HandleLook(const FInputActionValue& Value)
{
	if (!IsActionAllowed(false))
	{
		return;
	}

	const FVector2D LookAxis = Value.Get<FVector2D>();
	if (LookAxis.IsNearlyZero())
	{
		return;
	}

	const float YawDelta = LookAxis.X * LookSensitivityMultiplier;
	const float PitchDelta = LookAxis.Y * LookSensitivityMultiplier * (bInvertLookY ? 1.0f : -1.0f);
	AimPitch = FMath::Clamp(AimPitch + LookAxis.Y * 2.0f, -85.0f, 85.0f);
	if (Controller)
	{
		AddControllerYawInput(YawDelta);
		AddControllerPitchInput(PitchDelta);
	}
	else
	{
		AddActorLocalRotation(FRotator(0.0f, YawDelta, 0.0f));
	}
}

void AWormCharacter::HandleJump()
{
	if (!IsActionAllowed(false))
	{
		const FString PhaseStr = CachedTurnStateMachine.IsValid()
			? CachedTurnStateMachine->GetCurrentPhaseTag().ToString()
			: TEXT("NoStateMachine");
		UE_LOG(LogTemp, Warning, TEXT("AWormCharacter: HandleJump blocked — Phase=%s, bMove=%d, bFull=%d"),
			*PhaseStr, bMovementInputEnabled ? 1 : 0, bFullInputEnabled ? 1 : 0);
		return;
	}

	Jump();
}

void AWormCharacter::HandleAimToggle()
{
	if (!IsActionAllowed(true))
	{
		return;
	}

	ToggleAimMode();
}

void AWormCharacter::HandleWeaponCycle()
{
	if (!IsActionAllowed(true))
	{
		return;
	}

	CycleWeapon();
}

void AWormCharacter::HandleChargeFireStarted()
{
	if (!IsActionAllowed(true))
	{
		return;
	}

	ChargeFireStarted();
}

void AWormCharacter::HandleChargeFireCompleted()
{
	if (!bChargingFire)
	{
		return;
	}

	ChargeFireCompleted();
}

void AWormCharacter::ChargeFireStarted()
{
	bChargingFire = true;
	CurrentChargePower = 0.1f;
}

void AWormCharacter::ChargeFireCompleted()
{
	if (!bChargingFire)
	{
		return;
	}

	bChargingFire = false;

	// Schuss abgeben: Projektil mit geladener Kraft (inkl. 3D-Aim-Pitch) + GameMode ueber NotifyShotFired.
	if (!SelectedWeapon && GetWorld())
	{
		UClass* WeaponClassToSpawn = DefaultWeaponClass ? DefaultWeaponClass.Get() : AWormWeaponToolBase::StaticClass();
		if (AWormWeaponToolBase* SpawnedWeapon = GetWorld()->SpawnActor<AWormWeaponToolBase>(WeaponClassToSpawn))
		{
			WeaponInventory.Add(SpawnedWeapon);
			EquipWeapon(SpawnedWeapon);
			SelectedWeapon = SpawnedWeapon;
			SpawnedWeapon->SetSelected(true);
		}
	}

	if (SelectedWeapon)
	{
		const FRotator AimRot = Controller ? Controller->GetControlRotation() : FRotator(AimPitch, GetActorRotation().Yaw, 0.0f);
		const FVector FireDirection = AimRot.Vector();
		const FVector MuzzleLoc = GetActorLocation() + FireDirection * 80.0f + FVector(0.0f, 0.0f, 30.0f);
		SelectedWeapon->Fire(MuzzleLoc, FireDirection, BaseFireForce * CurrentChargePower);

		// Paket E: Audio-/VFX-Hook (BP-Überschreibung für Schuss-Sound/Effekte).
		OnWeaponFiredNative(SelectedWeapon, CurrentChargePower);
	}

	if (AWormGameMode* GameMode = Cast<AWormGameMode>(GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr))
	{
		GameMode->NotifyShotFired();
	}

	CurrentChargePower = 1.0f;
}

void AWormCharacter::RefreshTurnInputGating()
{
	// Cache invalidieren, wenn GameMode/StateMachine getauscht wurden (Hot-Seat).
	if (!CachedTurnStateMachine.IsValid())
	{
		AGameModeBase* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
		CachedGameMode = GameMode;
		CachedTurnStateMachine = GameMode ? GameMode->FindComponentByClass<UWormTurnStateMachine>() : nullptr;
	}

	const UWormTurnStateMachine* Machine = CachedTurnStateMachine.Get();
	if (!Machine)
	{
		// Keine State-Machine (Headless/Menu): volle Freigabe.
		SetTurnInputEnabled(true, true);
		return;
	}

	const FGameplayTag Phase = Machine->GetCurrentPhaseTag();
	const bool bIsAimPhase = Phase.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Aim")));
	const bool bIsRetreatPhase = Phase.MatchesTag(FGameplayTag::RequestGameplayTag(TEXT("Worms.Turn.Retreat")));

	if (bIsAimPhase)
	{
		SetTurnInputEnabled(true, true);
	}
	else if (bIsRetreatPhase)
	{
		SetTurnInputEnabled(false, true);
	}
	else
	{
		SetTurnInputEnabled(false, false);
	}
}

void AWormCharacter::HandleFireRope()
{
	if (!IsActionAllowed(false))
	{
		return;
	}

	FireRopeForTest(GetActorLocation() + GetActorForwardVector() * 3000.0f);
}

void AWormCharacter::HandleRopeLengthAdjust(const FInputActionValue& Value)
{
	if (!IsActionAllowed(false) || !RopeComponent || !RopeComponent->IsRopeAttached())
	{
		return;
	}

	RopeComponent->AdjustLength(RopeComponent->GetRopeLength() + Value.Get<FVector2D>().Y * 100.0f);
}

void AWormCharacter::HandleDetachRope()
{
	if (!IsActionAllowed(false))
	{
		return;
	}

	DetachRopeForTest();
}

void AWormCharacter::HandleJetpack()
{
	if (!IsActionAllowed(false))
	{
		return;
	}

	ToggleJetpackForTest();
}

void AWormCharacter::HandleParachute()
{
	if (!IsActionAllowed(false))
	{
		return;
	}

	ActivateParachute();
}

void AWormCharacter::HandleSkipTurn()
{
	if (!IsActionAllowed(true))
	{
		return;
	}

	if (AWormGameMode* GameMode = Cast<AWormGameMode>(GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr))
	{
		GameMode->SkipActiveTurn();
	}
}

void AWormCharacter::HandleBugReport()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWormBugReportSubsystem* Reports = GI->GetSubsystem<UWormBugReportSubsystem>())
		{
			Reports->RequestBugReport();
		}
	}
}

void AWormCharacter::CycleWeapon()
{
	if (WeaponInventory.IsEmpty())
	{
		return;
	}

	if (SelectedWeapon)
	{
		SelectedWeapon->SetSelected(false);
	}

	int32 CurrentIndex = WeaponInventory.IndexOfByKey(SelectedWeapon);
	const int32 NextIndex = (CurrentIndex == INDEX_NONE) ? 0 : (CurrentIndex + 1) % WeaponInventory.Num();

	SelectedWeapon = WeaponInventory[NextIndex];
	if (SelectedWeapon)
	{
		SelectedWeapon->SetSelected(true);
		EquipWeapon(SelectedWeapon);
	}
}

void AWormCharacter::ActivateParachute()
{
	if (UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->ActivateParachute();
		MoveComp->ResetParachuteDrag();
		// PeakFallSpeed-Reset: Fallschirm-Nutzung bricht die aktuelle Fall-Session.
		PeakFallSpeed = 0.0f;
	}
}

void AWormCharacter::DeactivateParachute()
{
	if (UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->DeactivateParachute();
	}
}

void AWormCharacter::FireRopeForTest(const FVector& TargetLocation)
{
	if (RopeComponent)
	{
		RopeComponent->FireRope(TargetLocation);

		// Paket E: Audio-/VFX-Hook bei Seil-Haftung (Anchor-Position).
		if (RopeComponent->IsRopeAttached())
		{
			OnRopeAttachedNative(RopeComponent->GetAnchorPoint());
		}
	}
}

void AWormCharacter::DetachRopeForTest()
{
	if (RopeComponent)
	{
		RopeComponent->DetachRope();
	}
}

void AWormCharacter::AdjustRopeLengthForTest(float NewLength)
{
	if (RopeComponent)
	{
		RopeComponent->AdjustLength(NewLength);
	}
}

void AWormCharacter::ToggleJetpackForTest()
{
	UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement());
	if (!MoveComp)
	{
		return;
	}

	if (MoveComp->IsJetpackActive())
	{
		MoveComp->DeactivateJetpack();
	}
	else
	{
		MoveComp->ActivateJetpack();
	}
}

void AWormCharacter::ToggleAimMode()
{
	SetAimMode(!bAimMode);
}

void AWormCharacter::SetAimMode(bool bInAimMode)
{
	bAimMode = bInAimMode;

	// P5.1: Trajectory-Preview im Aim-Mode ein-/ausblenden.
	if (BallisticsComponent)
	{
		if (bInAimMode)
		{
			UpdateAimTrajectoryPreview();
		}
		else
		{
			BallisticsComponent->HideTrajectory();
		}
	}
}

void AWormCharacter::UpdateAimTrajectoryPreview()
{
	if (!BallisticsComponent)
	{
		return;
	}

	const FRotator AimRot = Controller ? Controller->GetControlRotation() : GetBaseAimRotation();
	const FVector AimDir = AimRot.Vector();
	const FVector StartLoc = GetActorLocation() + AimDir * 100.0f + FVector(0.0f, 0.0f, 30.0f);
	const FVector InitialVel = AimDir * (BaseFireForce * CurrentChargePower);

	TArray<FWormTrajectoryPoint> Points;
	BallisticsComponent->PredictTrajectory(StartLoc, InitialVel, Points);
	BallisticsComponent->ShowTrajectory(Points);
}

void AWormCharacter::ResetAimMode()
{
	// Paket E: Aim-Zoom-Reset bei Zugwechsel (Kamera-Boom/Tick-Interpolation übernimmt).
	SetAimMode(false);
}

void AWormCharacter::Set2DModeEnabled(bool bEnabled)
{
	b2DModeEnabled = bEnabled;
	if (BallisticsComponent)
	{
		BallisticsComponent->Set2DPlaneLock(bEnabled);
	}

	if (bEnabled && CameraBoom)
	{
		// 2D: Seitkamera (Yaw 90°, Pitch 0°) → Wurm von der Seite.
		CameraBoom->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		CameraBoom->SetUsingAbsoluteRotation(true);
		CameraBoom->TargetArmLength = 1800.0f;
	}
	else if (CameraBoom)
	{
		// 3D-Reset: Rückbau auf Standard-Third-Person-Kamera.
		CameraBoom->SetRelativeRotation(FRotator(-25.0f, 0.0f, 0.0f));
		CameraBoom->SetUsingAbsoluteRotation(false);
	}
}

void AWormCharacter::DoBackflip()
{
	if (!b2DModeEnabled || bBackflipping)
	{
		return;
	}

	bBackflipping = true;
	BackflipRotation = 0.0f;

	// Aufwärts-Impuls (Sprung nach oben, Start des Backflips).
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		FVector Vel = MoveComp->Velocity;
		Vel.Z = 600.0f;
		MoveComp->Velocity = Vel;
	}

	// Laufende Animation: Tick() treibt BackflipRotation hoch, bis 360°.
}

void AWormCharacter::OnWeaponFiredNative_Implementation(AActor* FiredWeapon, float ChargePower)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}

void AWormCharacter::OnRopeAttachedNative_Implementation(const FVector& AnchorLocation)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}

void AWormCharacter::OnWormDamagedNative_Implementation(float DamageAmount, AActor* DamageCauser)
{
	// Default: nichts (BP-Klassen überschreiben für Sound-/VFX-Hooks).
}

void AWormCharacter::OnChargePowerChangedNative_Implementation(float NewPower)
{
	// Default: nichts (BP-Klassen überschreiben für HUD-Charge-Balken).
}

void AWormCharacter::EquipWeapon(AActor* WeaponActor)
{
	EquippedWeapon = WeaponActor;

	if (AWormWeaponToolBase* WeaponBase = Cast<AWormWeaponToolBase>(WeaponActor))
	{
		SelectedWeapon = WeaponBase;
	}

	if (EquippedWeapon)
	{
		EquippedWeapon->AttachToActor(this, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
}

bool AWormCharacter::IsSimulationSettled_Implementation() const
{
	if (Health <= 0.0f || GetActorLocation().Z < -500.0f)
	{
		return true;
	}

	if (bIsKnockedBack)
	{
		return false;
	}

	if (bIsFalling)
	{
		return false;
	}

	const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (MoveComp && MoveComp->MovementMode == MOVE_Falling)
	{
		return false;
	}

	return true;
}

void AWormCharacter::ApplyKnockbackExplosion(const FVector& ImpactPoint, float KnockbackForce, float Damage)
{
	if (Health <= 0.0f)
	{
		return;
	}

	const FVector ToWorm = GetActorLocation() - ImpactPoint;
	const float DistanceSq = ToWorm.SizeSquared();
	const float MaxRadiusSq = FMath::Square(2000.0f);
	if (DistanceSq > MaxRadiusSq)
	{
		return;
	}

	// Radial falloff: full damage at contact, zero at max range.
	const float Distance = FMath::Sqrt(DistanceSq);
	const float Falloff = FMath::Clamp(1.0f - Distance / 2000.0f, 0.0f, 1.0f);
	const float AppliedDamage = Damage * Falloff;

	if (AppliedDamage > 0.0f)
	{
		ApplyDamage(AppliedDamage, this);
	}

	// Launch impulse along the radial direction; upward bias so worms fly.
	const FVector Direction = ToWorm.GetSafeNormal();
	const FVector UpwardBias(0.0f, 0.0f, 0.5f);
	const FVector Impulse = (Direction + UpwardBias).GetSafeNormal() * KnockbackForce;

	// Direct velocity set for immediate, tick-independent response: LaunchCharacter's pending
	// launch is only consumed on the next movement tick and is a no-op in worlds without
	// ticking movement (e.g. headless automation). LaunchCharacter still provides the
	// movement-mode transition and the OnLaunched event; override semantics keep values identical.
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->Velocity = Impulse;
	}
	LaunchCharacter(Impulse, true, true);
	bIsKnockedBack = true;
	bFalling = false;
	bIsFalling = true;
	PeakFallSpeed = 0.0f;
}

void AWormCharacter::ApplyStatusEffect(const FGameplayTag& StatusTag, float Duration, float TickDamage)
{
	FWormActiveStatus* Existing = ActiveStatuses.FindByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });

	if (Existing)
	{
		Existing->RemainingDuration = FMath::Max(Existing->RemainingDuration, Duration);
		Existing->TickDamage = FMath::Max(Existing->TickDamage, TickDamage);
		return;
	}

	FWormActiveStatus NewStatus;
	NewStatus.StatusTag = StatusTag;
	NewStatus.RemainingDuration = Duration;
	NewStatus.TickDamage = TickDamage;
	ActiveStatuses.Add(NewStatus);
}

bool AWormCharacter::HasActiveStatus(const FGameplayTag& StatusTag) const
{
	return ActiveStatuses.ContainsByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });
}

float AWormCharacter::GetStatusRemainingDuration(const FGameplayTag& StatusTag) const
{
	const FWormActiveStatus* Found = ActiveStatuses.FindByPredicate(
		[&StatusTag](const FWormActiveStatus& S) { return S.StatusTag == StatusTag; });
	return Found ? Found->RemainingDuration : 0.0f;
}

void AWormCharacter::ProcessStatusEffects()
{
	for (FWormActiveStatus& Status : ActiveStatuses)
	{
		if (Status.TickDamage > 0.0f)
		{
			ApplyDamage(Status.TickDamage, this);
		}
		Status.RemainingDuration -= 1.0f;
	}

	ActiveStatuses.RemoveAllSwap([](const FWormActiveStatus& S) { return S.RemainingDuration <= 0.0f; });
}

void AWormCharacter::ProcessFallDamage()
{
	// Peak-fall-speed model: damage scales with speed above safe threshold.
	if (PeakFallSpeed <= SafeFallSpeed)
	{
		return;
	}

	const float ExcessSpeed = PeakFallSpeed - SafeFallSpeed;
	const float Damage = ExcessSpeed * 0.05f * FallDamageMultiplier;

	if (Damage > 0.0f)
	{
		ApplyDamage(Damage, this);
		OnFallDamage.Broadcast(Damage, this);
	}

	PeakFallSpeed = 0.0f;
}

void AWormCharacter::ApplyDamage(float Damage, AActor* DamageCauser)
{
	if (Health <= 0.0f || Damage <= 0.0f)
	{
		return;
	}

	Health = FMath::Max(0.0f, Health - Damage);
	OnDamageTaken.Broadcast(Damage, DamageCauser);

	// Paket E: Audio-/VFX-Feedback-Hook (BP-Überschreibung).
	OnWormDamagedNative(Damage, DamageCauser);

	if (Health <= 0.0f)
	{
		Die(DamageCauser);
	}
}

void AWormCharacter::Heal(float HealthAmount)
{
	if (HealthAmount <= 0.0f || Health <= 0.0f)
	{
		return;
	}

	Health = FMath::Min(MaxHealth, Health + HealthAmount);
	UE_LOG(LogTemp, Log, TEXT("AWormCharacter: Heal %f -> Health %f"), HealthAmount, Health);
}

void AWormCharacter::Die(AActor* /*DamageCauser*/)
{
	OnDeath.Broadcast(this);
	OnDeathNative.Broadcast(this);
	SetLifeSpan(3.0f);
}

// --- P3.1: Meta-Progression Perk Effects ---

void AWormCharacter::ApplyPerkEffects(UWormPerkAsset* Perk)
{
	if (!Perk)
	{
		return;
	}

	// Heavyweight: +MaxHP, -Knockback.
	if (Perk->MaxHPBonus > 0)
	{
		MaxHealth += Perk->MaxHPBonus;
		Health = FMath::Min(Health + Perk->MaxHPBonus, MaxHealth); // Heal by the bonus amount.
	}

	// Featherweight: -FallDamage.
	if (Perk->FallDamageReduction > 0.0f)
	{
		FallDamageMultiplier *= (1.0f - Perk->FallDamageReduction);
	}

	UE_LOG(LogTemp, Log, TEXT("AWormCharacter: Perk '%s' angewendet (MaxHP: %.0f, FallDmg: %.2f)"),
		*Perk->DisplayName, MaxHealth, FallDamageMultiplier);
}