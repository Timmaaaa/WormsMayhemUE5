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
#include "EnhancedInputLibrary.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

AWormCharacter::AWormCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UWormMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Lifecycle-Diagnose 2026-12-15: belegt, dass Instanzen (nicht nur CDO) konstruiert werden.
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] KONSTRUKTOR: AWormCharacter-Inferenz (TickEnabled=%d)"),
			PrimaryActorTick.bCanEverTick ? 1 : 0);
	}

	PrimaryActorTick.bCanEverTick = true;

	RopeComponent = CreateDefaultSubobject<UWormRopeComponent>(TEXT("RopeComponent"));

	// P5.5 Fix: MaxWalkSpeed sicherstellen (Default 600 cm/s, wir wollen min. 400).
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = 450.0f;
		MoveComp->MaxAcceleration = 2048.0f;
		MoveComp->DefaultLandMovementMode = MOVE_Walking;
		MoveComp->GravityScale = 1.0f;
		MoveComp->JumpZVelocity = 500.0f;
		MoveComp->MaxStepHeight = 45.0f;
		// Bugfix 2026-12-10: Steile Voxel-Boeschungen begehbar machen (65 Grad)
		// und Luftkontrolle fuer Spruenge zwischen Inseln erhoehen.
		MoveComp->SetWalkableFloorAngle(65.0f);
		MoveComp->AirControl = 0.85f;
		// Voxel-Komplexkollision: Flache Basis fuer Floor-Checks, damit FindFloor
		// boesige Voxel-Boeschungen nicht als unpassierbar verwirft.
		MoveComp->bUseFlatBaseForFloorChecks = true;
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
	// Visual-Meshes duerfen nie Kollision/Overlaps erzeugen — sonst blockiert
	// die Greybox-Geometrie die CharacterMovementComponent-Kapsel (FindFloor
	// trifft auf eigene Meshes, SafeMoveUpdatedComponent blockt, WASD stirbt).
	GreyboxMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GreyboxMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	GreyboxMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CapsuleMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CapsuleMesh.Succeeded())
	{
		GreyboxMesh->SetStaticMesh(CapsuleMesh.Object);
		GreyboxMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.6f));
	}

	GreyboxNose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxNose"));
	GreyboxNose->SetupAttachment(RootComponent);
	// Wie GreyboxMesh: reine Visual-Geometrie, keine Kollision (Blocker 1).
	GreyboxNose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GreyboxNose->SetCollisionResponseToAllChannels(ECR_Ignore);
	GreyboxNose->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		GreyboxNose->SetStaticMesh(CylinderMesh.Object);
		GreyboxNose->SetRelativeLocation(FVector(50.0f, 0.0f, 0.0f));
		GreyboxNose->SetRelativeScale3D(FVector(0.3f, 0.3f, 1.0f));
		GreyboxNose->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}

	// Input-Config vorab laden: SetupPlayerInputComponent darf nie ohne
	// DA_WormInputConfig binden (Zweiter Fallback in PostInitializeComponents).
	// FObjectFinder loest die Asset-Referenz bereits zur CDO-Zeit auf, also
	// VOR SetupPlayerInputComponent; StaticLoadObject bleibt Notnagel fuer
	// Faelle, in denen der Pfad zur Konstruktionszeit nicht aufloesbar ist.
	if (!InputConfig)
	{
		static ConstructorHelpers::FObjectFinder<UWormInputConfig> InputConfigAsset(
			TEXT("/Game/Input/DA_WormInputConfig.DA_WormInputConfig"));
		if (InputConfigAsset.Succeeded())
		{
			InputConfig = InputConfigAsset.Object;
		}
		else
		{
			InputConfig = Cast<UWormInputConfig>(StaticLoadObject(
				UWormInputConfig::StaticClass(), nullptr,
				TEXT("/Game/Input/DA_WormInputConfig.DA_WormInputConfig")));
		}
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

	// Blocker 2 (WASD-Fix): FindFloor-Check NACH dem Unstuck — der Unstuck
	// koennte die Kapsel vom Boden geloest haben; jetzt verifizieren, dass die
	// CMC einen behbaren Floor erkennt, sonst MOVE_Walking + Velocity nullen.
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		FFindFloorResult FloorInfo;
		MoveComp->FindFloor(GetActorLocation(), FloorInfo, true);
		const bool bFloorFound = FloorInfo.bBlockingHit && FloorInfo.bWalkableFloor;
		if (!bFloorFound)
		{
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] BeginPlay FindFloor FAILED (Blocking=%d Walkable=%d) — erzwinge MOVE_Walking. Loc=%s"),
				FloorInfo.bBlockingHit ? 1 : 0, FloorInfo.bWalkableFloor ? 1 : 0,
				*GetActorLocation().ToString());
			MoveComp->Velocity = FVector::ZeroVector;
			MoveComp->SetMovementMode(MOVE_Walking);
		}
		else
		{
			UE_LOG(LogTemp, Log, TEXT("[MOVE_DIAG] BeginPlay FindFloor ok — Walkable=%d MoveMode=%d"),
				FloorInfo.bWalkableFloor ? 1 : 0, static_cast<int32>(MoveComp->MovementMode.GetValue()));
		}
	}
}

void AWormCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Lifecycle-Diagnose 2026-12-15: erster Tick wird bedingungslos geloggt.
	static int32 FirstTickLogs = 0;
	if (FirstTickLogs < 4)
	{
		FirstTickLogs++;
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] ERSTER TICK #%d: %s Loc=%s"),
			FirstTickLogs, *GetName(), *GetActorLocation().ToString());
	}

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		// Einmalige Diagnose: Tick erreicht Character, aber CMC fehlt.
		static bool bWarnedNoMoveComp = false;
		if (!bWarnedNoMoveComp)
		{
			bWarnedNoMoveComp = true;
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Tick LAEUFT aber CharacterMovement FEHLT (%s)"), *GetName());
		}
		return;
	}

	// WASD-Bypass: CMC FindFloor erkennt Voxel-Terrain nicht (FloorDist=47.4 > MaxStepHeight=45)
	// → keine Acceleration. Wir setzen Velocity direkt, wenn Input da ist + Grounded-Probe Boden erkennt.
	if (MoveComp->MovementMode == MOVE_Walking)
	{
		// Input-Timeout: CachedMoveInput nach 0.1s ohne neuen Input nullen.
		const float CurrentTime = GetWorld()->GetTimeSeconds();
		const bool bInputActive = (CurrentTime - LastMoveInputTime) < 0.1f;

		if (bInputActive && !CachedMoveInput.IsNearlyZero())
		{
			const FVector DesiredVelocity = CachedMoveInput * MoveComp->MaxWalkSpeed;
			MoveComp->Velocity = DesiredVelocity;

			// Position direkt aktualisieren (CMC SafeMoveUpdatedComponent würde nichts bewegen).
			const FVector DeltaMove = DesiredVelocity * DeltaTime;
			AddActorWorldOffset(DeltaMove, true, nullptr, ETeleportType::TeleportPhysics);
		}
		else
		{
			// Input losgelassen oder Timeout: Velocity nullen + CachedMoveInput zurücksetzen.
			MoveComp->Velocity = FVector::ZeroVector;
			CachedMoveInput = FVector::ZeroVector;
		}
	}

	// Blocker 2 (WASD-Fix): 0.5s-getakteter Diagnose-Log — belegt, ob die CMC
	// Velocity/Acceleration waehrend MOVE_Falling blockt oder nullt.
	// Diagnose 2026-12-15: Tick-Aktivitaet + CachedMoveInput mitloggen, weil
	// der bisherige Tick-Log in keinem Logfile auftauchte (Tick-Verdacht).
	DiagTickTimer += DeltaTime;
	if (DiagTickTimer >= 0.5f)
	{
		DiagTickTimer = 0.0f;
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Tick LAEUFT: Loc=%s Vel=%s Mode=%d MaxWalk=%.0f Grounded=%d FloorDist=%.1f CachedMove=(%.2f, %.2f) TickEnabled=%d"),
			*GetActorLocation().ToString(),
			*MoveComp->Velocity.ToString(),
			static_cast<int32>(MoveComp->MovementMode.GetValue()),
			MoveComp->MaxWalkSpeed,
			MoveComp->IsMovingOnGround() ? 1 : 0,
			MoveComp->CurrentFloor.FloorDist,
			CachedMoveInput.X, CachedMoveInput.Y,
			IsActorTickEnabled() ? 1 : 0);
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

	// MOVE_Falling stuck-recovery: Die CMC-FindFloor-Erkennung kann die Voxel-
	// Komplexkollision verfehlen, worauf der Wurm mit ~0 Velocity in MOVE_Falling
	// haengen bleibt. Eigener Grounded-Probe unter der Kapsel (LineTrace +
	// Overlap, letzterer erkennt leichte Penetration in Voxel-Geometrie):
	// Boden erkannt -> Velocity nullen und MOVE_Walking erzwingen.
	// MOVE_Walking mit hohem FloorDist oder leerem CurrentFloor: Gleicher Grounded-Probe,
	// damit Wurm nicht in der Luft steht (FloorDist=47.4 > MaxStepHeight=45 oder CurrentFloor leer).
	const bool bNeedsGroundCheck = (MoveComp->MovementMode == MOVE_Falling && MoveComp->Velocity.IsNearlyZero(20.0f))
		|| (MoveComp->MovementMode == MOVE_Walking && (!MoveComp->CurrentFloor.bBlockingHit || MoveComp->CurrentFloor.FloorDist > 10.0f));

	if (bNeedsGroundCheck)
	{
		const UCapsuleComponent* Capsule = GetCapsuleComponent();
		if (Capsule && GetWorld())
		{
			const FVector CapBottom = GetActorLocation() - FVector(0.0f, 0.0f, Capsule->GetScaledCapsuleHalfHeight());
			FCollisionQueryParams GroundParams(SCENE_QUERY_STAT(WormGroundedCheck), false, this);

			FHitResult GroundHit;
			const bool bLineGrounded = GetWorld()->LineTraceSingleByChannel(
				GroundHit,
				CapBottom + FVector(0.0f, 0.0f, 5.0f),
				CapBottom - FVector(0.0f, 0.0f, MoveComp->MaxStepHeight + 5.0f),
				ECC_Pawn,
				GroundParams);

			const bool bOverlapGrounded = GetWorld()->OverlapBlockingTestByChannel(
				CapBottom - FVector(0.0f, 0.0f, Capsule->GetScaledCapsuleRadius() * 0.5f),
				FQuat::Identity,
				ECC_Pawn,
				FCollisionShape::MakeSphere(Capsule->GetScaledCapsuleRadius() * 0.8f),
				GroundParams);

			if (bLineGrounded || bOverlapGrounded)
			{
				if (MoveComp->MovementMode == MOVE_Falling)
				{
					MoveComp->Velocity = FVector::ZeroVector;
				}
				MoveComp->SetMovementMode(MOVE_Walking);

				// Grounded-Probe erkennt Boden, aber FindFloor() hat FloorDist=47.4 (zu hoch).
				// Wurm manuell nach unten snapen, damit Kapsel auf Boden steht.
				if (GroundHit.bBlockingHit || bOverlapGrounded)
				{
					const FVector SnapTarget = CapBottom + FVector(0.0f, 0.0f, 5.0f);
					const FVector NewLocation(GetActorLocation().X, GetActorLocation().Y, SnapTarget.Z + Capsule->GetScaledCapsuleHalfHeight());
					SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);

					UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Wurm gesnappt auf Boden — CapBottom=%.1f NewLoc=%.1f"),
						CapBottom.Z, NewLocation.Z);
				}

				// CMC-aktualisieren: FindFloor() neu triggern, damit CurrentFloor gesetzt wird.
				FFindFloorResult NewFloorInfo;
				MoveComp->FindFloor(GetActorLocation(), NewFloorInfo, true);
				if (NewFloorInfo.bBlockingHit && NewFloorInfo.bWalkableFloor)
				{
					MoveComp->CurrentFloor = NewFloorInfo;
				}

				// Diagnose: Floor-Distance nach Snap
				if (MoveComp->MovementMode == MOVE_Walking)
				{
					UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Grounded-Probe erzwang MOVE_Walking — FloorDist=%.1f Loc=%s"),
						MoveComp->CurrentFloor.FloorDist, *GetActorLocation().ToString());
				}
			}
		}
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
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Fall START: Loc=%s Vel=%s FallStartZ=%.1f"),
				*GetActorLocation().ToString(), *MoveComp->Velocity.ToString(), FallStartZ);
		}
		LastFallZ = GetActorLocation().Z;
		PeakFallSpeed = FMath::Max(PeakFallSpeed, -MoveComp->Velocity.Z);
		break;

	case MOVE_Walking:
	case MOVE_NavWalking:
	case MOVE_Swimming:
		if (bFalling)
		{
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] Fall ENDE -> MOVE_Walking: PeakFallSpeed=%.1f Vel=%s"),
				PeakFallSpeed, *MoveComp->Velocity.ToString());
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

	// Sicherstellen, dass die Input-Config vor dem Binden geladen ist.
	if (!InputConfig)
	{
		InputConfig = Cast<UWormInputConfig>(StaticLoadObject(
			UWormInputConfig::StaticClass(), nullptr,
			TEXT("/Game/Input/DA_WormInputConfig.DA_WormInputConfig")));
	}

	// Runtime-Fallback (2026-12-15): DA_WormInputConfig.uasset hat nur Move/Look
	// + IMC_WormNinjaRope gefüllt (DefaultIMC/AimIMC=NULL, AimToggle/ChargeFire/...=NULL),
	// weil die Asset-Felder im Editor nie gesetzt wurden. Damit die restlichen
	// Actions (Zielen/Laden-Feuern/Waffe-Wechsel/...) gebunden werden, fehlen Action-
	// Referenzen zur Laufzeit aus /Game/Input geladen — analog zum RuntimeIMC-Muster.
	if (InputConfig)
	{
		auto LoadAction = [](const TCHAR* Path) -> UInputAction*
		{
			return LoadObject<UInputAction>(nullptr, Path);
		};
		if (!InputConfig->AimToggleAction)   { InputConfig->AimToggleAction   = LoadAction(TEXT("/Game/Input/IA_ToggleAim.IA_ToggleAim")); }
		if (!InputConfig->ChargeFireAction)  { InputConfig->ChargeFireAction  = LoadAction(TEXT("/Game/Input/IA_ChargeFire.IA_ChargeFire")); }
		if (!InputConfig->WeaponCycleAction) { InputConfig->WeaponCycleAction = LoadAction(TEXT("/Game/Input/IA_CycleWeapon.IA_CycleWeapon")); }
		if (!InputConfig->JumpAction)        { InputConfig->JumpAction        = LoadAction(TEXT("/Game/Input/IA_Jump.IA_Jump")); }
		if (!InputConfig->FireRopeAction)    { InputConfig->FireRopeAction    = LoadAction(TEXT("/Game/Input/IA_FireRope.IA_FireRope")); }
		if (!InputConfig->RopeLengthAdjustAction) { InputConfig->RopeLengthAdjustAction = LoadAction(TEXT("/Game/Input/IA_RopeLength.IA_RopeLength")); }
		if (!InputConfig->DetachRopeAction)  { InputConfig->DetachRopeAction  = LoadAction(TEXT("/Game/Input/IA_DetachRope.IA_DetachRope")); }
		if (!InputConfig->JetpackAction)     { InputConfig->JetpackAction     = LoadAction(TEXT("/Game/Input/IA_Jetpack.IA_Jetpack")); }
		if (!InputConfig->ParachuteAction)   { InputConfig->ParachuteAction   = LoadAction(TEXT("/Game/Input/IA_Parachute.IA_Parachute")); }
		if (!InputConfig->SkipTurnAction)    { InputConfig->SkipTurnAction    = LoadAction(TEXT("/Game/Input/IA_SkipTurn.IA_SkipTurn")); }

		// Mapping-Kontexte fehlen ebenfalls (DefaultIMC/AimIMC=NULL im Asset) — die IMCs
		// enthalten die LMB/RMB-Mappings. Sie zur Laufzeit vernetzen, damit ApplyInputMappingContexts
		// sie attachen kann.
		auto LoadIMC = [](const TCHAR* Path) -> UInputMappingContext*
		{
			return LoadObject<UInputMappingContext>(nullptr, Path);
		};
		if (!InputConfig->DefaultMappingContext) { InputConfig->DefaultMappingContext = LoadIMC(TEXT("/Game/Input/IMC_WormDefault.IMC_WormDefault")); }
		if (!InputConfig->AimMappingContext)     { InputConfig->AimMappingContext     = LoadIMC(TEXT("/Game/Input/IMC_WormAim.IMC_WormAim")); }
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	// Diagnose: belegt, ob Config + Actions zum Bindzeitpunkt vorhanden sind.
	UE_LOG(LogTemp, Warning, TEXT("[INPUT_BIND] Config=%s MoveAction=%s AimAction=%s EnhancedInput=%d DefaultIMC=%s AimIMC=%s RopeIMC=%s"),
		InputConfig ? *InputConfig->GetName() : TEXT("NULL"),
		(InputConfig && InputConfig->MoveAction) ? *InputConfig->MoveAction->GetName() : TEXT("NULL"),
		(InputConfig && InputConfig->AimToggleAction) ? *InputConfig->AimToggleAction->GetName() : TEXT("NULL"),
		EnhancedInput ? 1 : 0,
		(InputConfig && InputConfig->DefaultMappingContext) ? *InputConfig->DefaultMappingContext->GetName() : TEXT("NULL"),
		(InputConfig && InputConfig->AimMappingContext) ? *InputConfig->AimMappingContext->GetName() : TEXT("NULL"),
		(InputConfig && InputConfig->NinjaRopeMappingContext) ? *InputConfig->NinjaRopeMappingContext->GetName() : TEXT("NULL"));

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

	// Guard: Ohne InputConfig/EnhancedInputComponent werden nur die Legacy-Keys
	// gebunden (kein Crash, klare Diagnose im Log).
	UE_LOG(LogTemp, Warning, TEXT("[INPUT_BIND] GUARD: Legacy-Fallback aktiv (EnhancedInput=%d, InputConfig=%s)"),
		EnhancedInput ? 1 : 0,
		InputConfig ? *InputConfig->GetName() : TEXT("NULL"));

	if (PlayerInputComponent)
	{
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AWormCharacter::ToggleAimMode);
		PlayerInputComponent->BindKey(EKeys::F12, IE_Pressed, this, &AWormCharacter::HandleBugReport);
	}
}

void AWormCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Lifecycle-Diagnose 2026-12-15: Actor-Registrierung erreicht?
	UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] POSTINIT: %s - CanEverTick=%d TickEnabled=%d WorldBegunPlay=%d"),
		*GetName(),
		PrimaryActorTick.bCanEverTick ? 1 : 0,
		PrimaryActorTick.IsTickFunctionEnabled() ? 1 : 0,
		(GetWorld() && GetWorld()->HasBegunPlay()) ? 1 : 0);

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

bool AWormCharacter::IsMoveIMCSanitized(const UInputMappingContext* IMC) const
{
	if (!IMC || !InputConfig || !InputConfig->MoveAction)
	{
		return false;
	}
	int32 NumW = 0, NumA = 0, NumS = 0, NumD = 0;
	bool bWSwizzleOnly = false, bANegateOnly = false, bSSwizzleNegate = false, bDPlain = false;
	for (const FEnhancedActionKeyMapping& Mapping : IMC->GetMappings())
	{
		if (Mapping.Action != InputConfig->MoveAction)
		{
			continue;
		}
		bool bSwizzle = false;
		bool bNegate = false;
		for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
		{
			if (Cast<UInputModifierSwizzleAxis>(Modifier))
			{
				bSwizzle = true;
			}
			if (Cast<UInputModifierNegate>(Modifier))
			{
				bNegate = true;
			}
		}
		const FKey Key = Mapping.Key;
		if (Key == EKeys::W)
		{
			++NumW;
			bWSwizzleOnly = bSwizzle && !bNegate;
		}
		else if (Key == EKeys::A)
		{
			++NumA;
			bANegateOnly = bNegate && !bSwizzle;
		}
		else if (Key == EKeys::S)
		{
			++NumS;
			bSSwizzleNegate = bSwizzle && bNegate;
		}
		else if (Key == EKeys::D)
		{
			++NumD;
			bDPlain = !bSwizzle && !bNegate;
		}
	}
	return NumW == 1 && NumA == 1 && NumS == 1 && NumD == 1
		&& bWSwizzleOnly && bANegateOnly && bSSwizzleNegate && bDPlain;
}

UInputMappingContext* AWormCharacter::EnsureRuntimeMoveIMC()
{
	// Idempotent pro Character: ein transienter IMC mit korrekten WASD-Moddifiern.
	// Asset-IMCs verlieren Swizzle/Negate-Modifier beim Speichern ueber Python-Tools
	// (map_key() liefert eine Kopie; set_editor_property auf Rueckgabewert verpufft),
	// weswegen alle Keys nur die X-Achse fuellen: RawAxis=(1,0) fuer WASD.
	// Cache nur nutzen, wenn der bestehende IMC schon WASD + Aim/Fire/Jump/Cycle
	// hat — sonst (z. B. vor dem Aim/Fire-Safety-Net) fehlten die neuen Mappings.
	auto HasMapping = [](const UInputMappingContext* IMC, const UInputAction* Action, const FKey& InKey) -> bool
	{
		if (!IMC || !Action)
		{
			return true; // Action fehlt -> nicht blockieren
		}
		for (const FEnhancedActionKeyMapping& Mapping : IMC->GetMappings())
		{
			if (Mapping.Action == Action && Mapping.Key == InKey)
			{
				return true;
			}
		}
		return false;
	};
	const bool bHasAimFire = HasMapping(RuntimeMoveIMC, InputConfig ? InputConfig->AimToggleAction : nullptr, EKeys::RightMouseButton)
		&& HasMapping(RuntimeMoveIMC, InputConfig ? InputConfig->ChargeFireAction : nullptr, EKeys::LeftMouseButton);
	if (RuntimeMoveIMC && IsMoveIMCSanitized(RuntimeMoveIMC) && bHasAimFire)
	{
		return RuntimeMoveIMC;
	}

	RuntimeMoveIMC = NewObject<UInputMappingContext>(this, TEXT("WormRuntimeMoveIMC"));
	UInputMappingContext* RuntimeIMC = RuntimeMoveIMC;
	if (!InputConfig || !InputConfig->MoveAction)
	{
		return nullptr;
	}

	const UInputAction* MoveAction = InputConfig->MoveAction;
	const UInputAction* LookAction = InputConfig->LookAction;

	auto MakeSwizzleYXZ = [this]()
	{
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(this);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		return Swizzle;
	};
	auto MakeNegate = [this]()
	{
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(this);
		Negate->bX = true;
		Negate->bY = true;
		Negate->bZ = true;
		return Negate;
	};

	// W = Swizzle YXZ (1D X-Wert -> 2D Y-Achse), S = Swizzle + Negate,
	// D = plain X+, A = Negate X-. Look-Mapping wie in 4b1bc6c (WORKING WASD):
	// Mouse2D -> LookAction, damit Maus-Aim auch bei korrupten Asset-IMCs greift.
	{
		FEnhancedActionKeyMapping& Mapping = RuntimeIMC->MapKey(MoveAction, EKeys::W);
		Mapping.Modifiers.Add(MakeSwizzleYXZ());
	}
	{
		FEnhancedActionKeyMapping& Mapping = RuntimeIMC->MapKey(MoveAction, EKeys::S);
		Mapping.Modifiers.Add(MakeSwizzleYXZ());
		Mapping.Modifiers.Add(MakeNegate());
	}
	RuntimeIMC->MapKey(MoveAction, EKeys::D);
	{
		FEnhancedActionKeyMapping& Mapping = RuntimeIMC->MapKey(MoveAction, EKeys::A);
		Mapping.Modifiers.Add(MakeNegate());
	}
	if (LookAction)
	{
		RuntimeIMC->MapKey(LookAction, EKeys::Mouse2D);
	}

	// Safety-Net (2026-12-15): Zielen + Laden-/Feuern auch bei korrupten/leeren
	// Asset-IMCs. RightMouseButton -> AimToggle, LeftMouseButton -> ChargeFire,
	// Tab -> WeaponCycle, Space -> Jump.
	if (InputConfig->AimToggleAction)
	{
		RuntimeIMC->MapKey(InputConfig->AimToggleAction, EKeys::RightMouseButton);
	}
	if (InputConfig->ChargeFireAction)
	{
		RuntimeIMC->MapKey(InputConfig->ChargeFireAction, EKeys::LeftMouseButton);
	}
	if (InputConfig->WeaponCycleAction)
	{
		RuntimeIMC->MapKey(InputConfig->WeaponCycleAction, EKeys::Tab);
	}
	if (InputConfig->JumpAction)
	{
		RuntimeIMC->MapKey(InputConfig->JumpAction, EKeys::SpaceBar);
	}

	UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] RuntimeMoveIMC erstellt: %d Mappings (Move=%s)"),
		RuntimeIMC->GetMappings().Num(), *MoveAction->GetName());
	return RuntimeIMC;
}

void AWormCharacter::SanitizeMoveIMC(UInputMappingContext* IMC, bool bAddMoveKeysIfMissing)
{
	// Asset-IMCs vor dem Attach reparieren: fehlende WASD-Keys + Swizzle/Negate-
	// Modifier werden nachgetragen. C++ MapKey liefert eine Referenz auf das
	// interne Mapping (anders als die Python map_key-Kopie), Modifier lassen
	// sich direkt am Array-Element anhaengen.
	if (!IMC || !InputConfig || !InputConfig->MoveAction)
	{
		return;
	}

	bool bModified = false;
	auto HasModifierOfClass = [](const FEnhancedActionKeyMapping& Mapping, UClass* Class)
	{
		for (const TObjectPtr<UInputModifier>& Modifier : Mapping.Modifiers)
		{
			if (Modifier && Modifier->GetClass() == Class)
			{
				return true;
			}
		}
		return false;
	};
	auto MakeSwizzleYXZ = [this]()
	{
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(this);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		return Swizzle;
	};
	auto MakeNegate = [this]()
	{
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(this);
		Negate->bX = true;
		Negate->bY = true;
		Negate->bZ = true;
		return Negate;
	};

	// DefaultKeyMappings ist protected; oeffentlicher Zugriff via GetMapping(Index).
	for (int32 MappingIndex = 0; MappingIndex < IMC->GetMappings().Num(); ++MappingIndex)
	{
		FEnhancedActionKeyMapping& Mapping = IMC->GetMapping(MappingIndex);
		if (Mapping.Action != InputConfig->MoveAction)
		{
			continue;
		}
		const FKey Key = Mapping.Key;
		if (Key == EKeys::W && !HasModifierOfClass(Mapping, UInputModifierSwizzleAxis::StaticClass()))
		{
			Mapping.Modifiers.Add(MakeSwizzleYXZ());
			bModified = true;
		}
		else if (Key == EKeys::S)
		{
			if (!HasModifierOfClass(Mapping, UInputModifierSwizzleAxis::StaticClass()))
			{
				Mapping.Modifiers.Add(MakeSwizzleYXZ());
				bModified = true;
			}
			if (!HasModifierOfClass(Mapping, UInputModifierNegate::StaticClass()))
			{
				Mapping.Modifiers.Add(MakeNegate());
				bModified = true;
			}
		}
		else if (Key == EKeys::A && !HasModifierOfClass(Mapping, UInputModifierNegate::StaticClass()))
		{
			Mapping.Modifiers.Add(MakeNegate());
			bModified = true;
		}
	}

	// Fehlende WASD-Keys nur im Default-Kontext ergaenzen (Aim/NinjaRope duerfen kein WASD haben).
	if (bAddMoveKeysIfMissing)
	{
		auto AddIfMissing = [&](FKey Key, bool bSwizzle, bool bNegate)
		{
			for (const FEnhancedActionKeyMapping& Mapping : IMC->GetMappings())
			{
				if (Mapping.Action == InputConfig->MoveAction && Mapping.Key == Key)
				{
					return;
				}
			}
			FEnhancedActionKeyMapping& Mapping = IMC->MapKey(InputConfig->MoveAction, Key);
			if (bSwizzle)
			{
				Mapping.Modifiers.Add(MakeSwizzleYXZ());
			}
			if (bNegate)
			{
				Mapping.Modifiers.Add(MakeNegate());
			}
			bModified = true;
		};
		AddIfMissing(EKeys::W, true, false);
		AddIfMissing(EKeys::S, true, true);
		AddIfMissing(EKeys::D, false, false);
		AddIfMissing(EKeys::A, false, true);
	}

	if (bModified)
	{
		UEnhancedInputLibrary::RequestRebuildControlMappingsUsingContext(IMC, true);
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] IMC %s zur Laufzeit saniert (Modifier nachgetragen, AddKeys=%d)"),
			*IMC->GetName(), bAddMoveKeysIfMissing ? 1 : 0);
	}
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
		SanitizeMoveIMC(InputConfig->DefaultMappingContext, true);
		CandidateContexts.Add(InputConfig->DefaultMappingContext);
	}
	if (InputConfig->AimMappingContext)
	{
		SanitizeMoveIMC(InputConfig->AimMappingContext, false);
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
		// Safety-Net (Stand 4b1bc6c "WORKING WASD"): Transienten Runtime-IMC mit
		// garantierten WASD-Moddifiern + Mouse2D->Look unbedingt attachen, damit
		// Movement/Aim auch bei korrupten Asset-IMCs funktionieren.
		if (UInputMappingContext* RuntimeIMC = EnsureRuntimeMoveIMC())
		{
			Subsystem->AddMappingContext(RuntimeIMC, 1);
			ActiveMappingContexts.Add(RuntimeIMC);
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] RuntimeMoveIMC an Subsystem attached (Priority 1)"));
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
	// [MOVE_DIAG]: Temporäre Diagnose — belegt, dass und mit welchen Werten
	// HandleMove aufgerufen wird (WASD-Debug, siehe CURRENT_STATE_AND_TODOs.md).
	const FVector2D RawAxis = Value.Get<FVector2D>();
	const UWormTurnStateMachine* DiagMachine = CachedTurnStateMachine.Get();
	const FGameplayTag DiagPhaseTag = DiagMachine ? DiagMachine->GetCurrentPhaseTag() : FGameplayTag();
	const AWormGameMode* DiagGameMode = GetWorld() ? Cast<AWormGameMode>(GetWorld()->GetAuthGameMode()) : nullptr;
	const UCharacterMovementComponent* DiagMoveComp = GetCharacterMovement();

	UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] HandleMove aufgerufen: RawAxis=(%.2f, %.2f) Controller=%s Local=%d IsActiveWorm=%d Phase=%s MoveMode=%d MaxWalk=%.0f b2DMode=%d"),
		RawAxis.X, RawAxis.Y,
		Controller ? *Controller->GetName() : TEXT("None"),
		(Controller && Controller->IsLocalController()) ? 1 : 0,
		(DiagGameMode && DiagGameMode->GetActiveWorm() == this) ? 1 : 0,
		*DiagPhaseTag.ToString(),
		DiagMoveComp ? static_cast<int32>(DiagMoveComp->MovementMode.GetValue()) : -1,
		DiagMoveComp ? DiagMoveComp->MaxWalkSpeed : 0.0f,
		b2DModeEnabled ? 1 : 0);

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
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] HandleMove BLOCKED (Gating): Phase=%s bMove=%d bFull=%d"),
			*DiagPhaseTag.ToString(), bMovementInputEnabled ? 1 : 0, bFullInputEnabled ? 1 : 0);
		return;
	}

	FVector2D MoveAxis = RawAxis;

	// WASD-Debounce: Bei fehlerhaftem IMC (alle Keys fuellen nur X-Achse, z.B.
	// nach Python-Asset-Korruption ohne Swizzle-Modifier) wuerde W wie D wirken.
	// Keys mit |X|~1 und Y~0 koennen A/D oder korrektes W sein — erst wenn eine
	// zweite Quelle (Y-Achse) gegensteuert, entscheidet sich die Achse.
	UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] HandleMove RawAxis=(%.2f, %.2f)"), RawAxis.X, RawAxis.Y);

	if (MoveAxis.IsNearlyZero())
	{
		const float Axis1D = Value.Get<float>();
		if (!FMath::IsNearlyZero(Axis1D))
		{
			MoveAxis.Y = Axis1D;
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] HandleMove ABBRUCH: Null-Vektor (1D=%.2f)"), Axis1D);
			CachedMoveInput = FVector::ZeroVector;
			return;
		}
	}

	if (b2DModeEnabled)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] AddMovementInput 2D: Forward * %.2f"), MoveAxis.X);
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

	UE_LOG(LogTemp, Warning, TEXT("[MOVE_DIAG] AddMovementInput: Forward=(%.2f, %.2f, %.2f) Scale=%.2f Right=(%.2f, %.2f, %.2f) Scale=%.2f"),
		ForwardDir.X, ForwardDir.Y, ForwardDir.Z, MoveAxis.Y,
		RightDir.X, RightDir.Y, RightDir.Z, MoveAxis.X);

	// Achsen-Korrektur: MoveAxis.X = horizontal (A=-1, D=+1), MoveAxis.Y = vertikal (W=+1, S=-1)
	// ForwardDir = vorwärts, RightDir = rechts
	AddMovementInput(ForwardDir, MoveAxis.Y);  // W=+1 (vorwärts), S=-1 (rückwärts)
	AddMovementInput(RightDir, MoveAxis.X);    // D=+1 (rechts), A=-1 (links)

	// WASD-Bypass: Input-Vektor speichern, damit Tick ihn direkt auf Velocity anwenden kann.
	CachedMoveInput = (ForwardDir * MoveAxis.Y + RightDir * MoveAxis.X).GetClampedToMaxSize(1.0f);
	LastMoveInputTime = GetWorld()->GetTimeSeconds();

	// P5.1A: Sync movement input to clients
	ReplicatedMoveInputX = MoveAxis.X;
	ReplicatedMoveInputY = MoveAxis.Y;
	SyncMovementStateToClients();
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

	// P5.1A: Sync aim pitch to clients
	ReplicatedAimPitch = AimPitch;
	SyncMovementStateToClients();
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

		// P5.1A: Sync parachute state to clients
		ReplicatedParachuteActive = MoveComp->IsParachuteActive();
		SyncMovementStateToClients();
	}
}

void AWormCharacter::DeactivateParachute()
{
	if (UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement()))
	{
		MoveComp->DeactivateParachute();

		// P5.1A: Sync parachute state to clients
		ReplicatedParachuteActive = MoveComp->IsParachuteActive();
		SyncMovementStateToClients();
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

		// P5.1A: Sync rope state to clients
		ReplicatedRopeAnchor = RopeComponent->GetAnchorPoint();
		ReplicatedRopeLength = RopeComponent->GetRopeLength();
		SyncMovementStateToClients();
	}
}

void AWormCharacter::DetachRopeForTest()
{
	if (RopeComponent)
	{
		RopeComponent->DetachRope();

		// P5.1A: Sync rope detach to clients
		ReplicatedRopeAnchor = FVector::ZeroVector;
		ReplicatedRopeLength = 0.0f;
		SyncMovementStateToClients();
	}
}

void AWormCharacter::AdjustRopeLengthForTest(float NewLength)
{
	if (RopeComponent)
	{
		RopeComponent->AdjustLength(NewLength);

		// P5.1A: Sync rope length to clients
		ReplicatedRopeLength = RopeComponent->GetRopeLength();
		SyncMovementStateToClients();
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

	// P5.1A: Sync jetpack state to clients
	ReplicatedJetpackActive = MoveComp->IsJetpackActive();
	SyncMovementStateToClients();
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

void AWormCharacter::PlayTauntSound(const FString& EventTag)
{
	// Section D: Taunt-/Voicebank-Rad
	// Spielt den Sound-Slot eines Voicebank-Events (via WormsModSDK oder Fallback).
	// WormsCore hat keine direkte Abhängigkeit auf WormsModSDK;
	// der Sound-Playback wird über ein BlueprintNativeEvent oder
	// eine indirecte Subsystem-Abfrage gelöst.
	//
	// Für Headless-Tests: Log nur.
	UE_LOG(LogTemp, Log, TEXT("AWormCharacter::PlayTauntSound: VoicebankId=%s, EventTag=%s"),
		*EquippedVoicebankId, *EventTag);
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

	LastDamager = DamageCauser;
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

// --- P5.1A: Replicated Movement/Aim State ---

void AWormCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWormCharacter, ReplicatedAimPitch);
	DOREPLIFETIME(AWormCharacter, ReplicatedJetpackActive);
	DOREPLIFETIME(AWormCharacter, ReplicatedParachuteActive);
	DOREPLIFETIME(AWormCharacter, ReplicatedRopeAnchor);
	DOREPLIFETIME(AWormCharacter, ReplicatedRopeLength);
	DOREPLIFETIME(AWormCharacter, ReplicatedMoveInputX);
	DOREPLIFETIME(AWormCharacter, ReplicatedMoveInputY);
	DOREPLIFETIME(AWormCharacter, ReplicatedActorLocation);
	DOREPLIFETIME(AWormCharacter, ReplicatedActorYaw);
	DOREPLIFETIME(AWormCharacter, ReplicatedActorPitch);
}

void AWormCharacter::SyncMovementStateToClients()
{
	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	// Sync movement input
	ReplicatedMoveInputX = CachedMoveInput.X;
	ReplicatedMoveInputY = CachedMoveInput.Y;

	// Sync aim pitch
	ReplicatedAimPitch = AimPitch;

	// Sync actor state
	ReplicatedActorLocation = GetActorLocation();
	ReplicatedActorYaw = GetActorRotation().Yaw;
	ReplicatedActorPitch = GetActorRotation().Pitch;

	// Sync rope state
	if (RopeComponent)
	{
		ReplicatedRopeAnchor = RopeComponent->GetAnchorPoint();
		ReplicatedRopeLength = RopeComponent->GetRopeLength();
	}

	// Sync jetpack/parachute state
	UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement());
	if (MoveComp)
	{
		ReplicatedJetpackActive = MoveComp->IsJetpackActive();
		ReplicatedParachuteActive = MoveComp->IsParachuteActive();
	}
}

void AWormCharacter::OnRep_AimPitch()
{
	AimPitch = ReplicatedAimPitch;
}

void AWormCharacter::OnRep_JetpackActive()
{
	UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement());
	if (MoveComp)
	{
		if (ReplicatedJetpackActive)
		{
			MoveComp->ActivateJetpack();
		}
		else
		{
			MoveComp->DeactivateJetpack();
		}
	}
}

void AWormCharacter::OnRep_ParachuteActive()
{
	UWormMovementComponent* MoveComp = Cast<UWormMovementComponent>(GetCharacterMovement());
	if (MoveComp)
	{
		if (ReplicatedParachuteActive)
		{
			MoveComp->ActivateParachute();
		}
		else
		{
			MoveComp->DeactivateParachute();
		}
	}
}

void AWormCharacter::OnRep_RopeAnchor()
{
	if (RopeComponent)
	{
		RopeComponent->SetAnchorPoint(ReplicatedRopeAnchor);
		RopeComponent->UpdateRopeVisuals();
	}
}

void AWormCharacter::OnRep_RopeLength()
{
	if (RopeComponent)
	{
		RopeComponent->AdjustLength(ReplicatedRopeLength);
	}
}

void AWormCharacter::OnRep_MoveInputX()
{
	CachedMoveInput.X = ReplicatedMoveInputX;
}

void AWormCharacter::OnRep_MoveInputY()
{
	CachedMoveInput.Y = ReplicatedMoveInputY;
}

void AWormCharacter::OnRep_ReplicatedLocation()
{
	SetActorLocation(ReplicatedActorLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void AWormCharacter::OnRep_ReplicatedYaw()
{
	FRotator NewRot = GetActorRotation();
	NewRot.Yaw = ReplicatedActorYaw;
	SetActorRotation(NewRot);
}

void AWormCharacter::OnRep_ReplicatedPitch()
{
	FRotator NewRot = GetActorRotation();
	NewRot.Pitch = ReplicatedActorPitch;
	SetActorRotation(NewRot);
}