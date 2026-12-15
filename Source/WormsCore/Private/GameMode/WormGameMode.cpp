#include "GameMode/WormGameMode.h"
#include "GameMode/WormGameState.h"
#include "GameMode/WormPlayerState.h"
#include "GameMode/WormSpectatorState.h"
#include "Replay/WormKillcamTypes.h"
#include "AI/WormAIController.h"
#include "Turn/WormSchemeAsset.h"
#include "Turn/WormTurnStateMachine.h"
#include "Turn/WormTurnStateAim.h"
#include "Turn/WormTurnStateRetreat.h"
#include "Turn/WormTurnStatePostActionResolve.h"
#include "Turn/WormTurnStateTurnStart.h"
#include "Turn/WormTurnStateTurnEnd.h"
#include "Turn/WormTurnStateRealTimeBattle.h"
#include "Movement/WormCharacter.h"
#include "Weapons/WormProjectileBase.h"
#include "Weapons/WormWeaponToolBase.h"
#include "WormsCore.h"
#include "Weapons/WormWeaponDefinition.h"
#include "Weapons/WormPayloadRegistry.h"
#include "UI/WormHUDWidget.h"
#include "UI/WormMainMenuWidget.h"
#include "UI/WormCombatFeedback.h"
#include "Settings/WormSettingsSubsystem.h"
#include "GameMode/WormGameInstance.h"
#include "Engine/GameInstance.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Voxel/WormIslandGenerator.h"
#include "World/WormCratePickup.h"
#include "World/WormDestructibleProp.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "EngineUtils.h"
#include "Blueprint/UserWidget.h"
#include "HAL/PlatformFileManager.h"
#include "Components/StaticMeshComponent.h"
#include "WormsCoreTags.h"

AWormGameMode::AWormGameMode()
{
	// Set AWormCharacter as DefaultPawnClass to prevent UE5.8 TNotNull crash.
	// Null assignment during CDO init triggers TNotNull assertion in Engine.
	DefaultPawnClass = AWormCharacter::StaticClass();
	// P5.1A: Server-authoritative GameState/PlayerState.
	GameStateClass = AWormGameState::StaticClass();
	PlayerStateClass = AWormPlayerState::StaticClass();
	TurnStateMachine = CreateDefaultSubobject<UWormTurnStateMachine>(TEXT("TurnStateMachine"));
}

void AWormGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// P5.2: Sudden Death Wasserpegel initial (KillZ default).
	CurrentWaterZ = -500.0f;

	TurnStates.Empty();
	TurnStates.Add(NewObject<UWormTurnStateTurnStart>(this));
	TurnStates.Add(NewObject<UWormTurnStateAim>(this));
	TurnStates.Add(NewObject<UWormTurnStatePostActionResolve>(this));
	TurnStates.Add(NewObject<UWormTurnStateRetreat>(this));
	TurnStates.Add(NewObject<UWormTurnStateTurnEnd>(this));
	TurnStates.Add(NewObject<UWormTurnStateRealTimeBattle>(this));

	if (TurnStateMachine)
	{
		if (!TurnStateMachine->IsRegistered())
		{
			TurnStateMachine->RegisterComponent();
		}
		TurnStateMachine->Activate(true);

		for (const TObjectPtr<UWormTurnStateBase>& State : TurnStates)
		{
			TurnStateMachine->RegisterState(State);
		}
	}

	if (ActiveScheme)
	{
		TurnTimeRemaining = ActiveScheme->TurnTimeSeconds;
		bIs2DModeActive = ActiveScheme->bIs2DMode;
		bIsRealTimeModeActive = ActiveScheme->bIsRealTimeMode;

		// P5.1C: Multi-Team-Konfiguration aus Scheme übernehmen.
		MaxTeamCount = FMath::Clamp(ActiveScheme->MaxTeamCount, 2, 6);
		WormsPerTeam = ActiveScheme->bIsRealTimeMode ? 1 : ActiveScheme->WormsPerTeam;

		// P5.1D: Hot-Seat-Modus aus Scheme übernehmen.
		bIsHotSeatActive = ActiveScheme->bEnableHotSeat;
		if (bIsHotSeatActive)
		{
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Hot-Seat-Modus aktiv (SharedTeam=%d)"),
				ActiveScheme->bAllowSharedTeam ? 1 : 0);
		}

		// Tournament: Fairness-Optionen aus Scheme übernehmen.
		bTournamentMetaPerksDisabled = ActiveScheme->bDisableMetaPerks;
		bTournamentRandomSpawn = ActiveScheme->bRandomizeSpawnDistribution;
		bTournamentSuddenDeathGrace = ActiveScheme->SuddenDeathGraceTurns > 0;
		TournamentMaxTurnLimit = ActiveScheme->MaxTurnLimit;
		bTournamentTurnLimitReached = false;

		if (bTournamentMetaPerksDisabled || bTournamentRandomSpawn || TournamentMaxTurnLimit > 0 || bTournamentSuddenDeathGrace)
		{
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Tournament-Modus — MetaPerks=%d RandomSpawn=%d GraceTurns=%d MaxTurns=%d"),
				bTournamentMetaPerksDisabled ? 1 : 0,
				bTournamentRandomSpawn ? 1 : 0,
				ActiveScheme->SuddenDeathGraceTurns,
				TournamentMaxTurnLimit);
		}

		// P2.3: Level-Wind aus Scheme setzen.
		if (ActiveScheme->WindStrength > 0.0f)
		{
			const float WindRad = FMath::DegreesToRadians(ActiveScheme->WindDirectionDegrees);
			WindVelocity = FVector(FMath::Cos(WindRad), FMath::Sin(WindRad), 0.0f) * ActiveScheme->WindStrength;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Level-Wind gesetzt (%.0f cm/s @ %.0f°)"),
				ActiveScheme->WindStrength, ActiveScheme->WindDirectionDegrees);
		}

		// P2.4: Echtzeit-Modus Timer initialisieren.
		if (bIsRealTimeModeActive)
		{
			RealTimeMatchTimeRemaining = ActiveScheme->RealTimeMatchDurationSeconds;
			RealTimeSuddenDeathTimeRemaining = ActiveScheme->SuddenDeathTimeSeconds;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Echtzeit-Modus aktiv (%.0fs Match, %.0fs Sudden-Death)"),
				RealTimeMatchTimeRemaining, RealTimeSuddenDeathTimeRemaining);
		}
	}

	// P1.4: Parameter aus GameInstance übernehmen (MainMenu → GameMode-Übergabe).
	if (UWormGameInstance* WormGI = Cast<UWormGameInstance>(GetGameInstance()))
	{
		if (!ActiveScheme)
		{
			MaxTeamCount = FMath::Clamp(WormGI->SkirmishTeamCount, 2, 6);
			WormsPerTeam = WormGI->SkirmishWormsPerTeam;
			bIs2DModeActive = WormGI->Skirmish2DMode;
			bIsRealTimeModeActive = WormGI->SkirmishRealtimeMode;
			TurnTimeRemaining = 30.0f;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: P1.4 Params aus GameInstance — Teams=%d Worms=%d 2D=%d RT=%d"),
				MaxTeamCount, WormsPerTeam, WormGI->Skirmish2DMode ? 1 : 0, WormGI->SkirmishRealtimeMode ? 1 : 0);
		}
		else
		{
			// Scheme vorhanden: GameInstance-Werte nur als Override wenn > 0.
			if (WormGI->SkirmishTeamCount > 0) MaxTeamCount = FMath::Clamp(WormGI->SkirmishTeamCount, 2, 6);
			if (WormGI->SkirmishWormsPerTeam > 0) WormsPerTeam = WormGI->SkirmishWormsPerTeam;
			if (WormGI->Skirmish2DMode) bIs2DModeActive = true;
			if (WormGI->SkirmishRealtimeMode) bIsRealTimeModeActive = true;
		}
	}

	// P2/P2.2: Runtime-Payloads fuer alle Waffen-DAs unter /Game/Weapons bauen.
	PayloadRegistry = NewObject<UWormPayloadRegistry>(this);
	PayloadRegistry->Initialize();
	PopulateWeaponPayloads();

	// P1.3: Persistentes Settings-Game sicherstellen (Presets/Audio beim Spielstart anwenden).
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWormSettingsSubsystem* Settings = GI->GetSubsystem<UWormSettingsSubsystem>())
		{
			Settings->LoadSettings();
		}
	}

	// P5.1A: Cache GameState reference for server-authoritative replication.
	WormGameState = GetGameState<AWormGameState>();
	if (WormGameState)
	{
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: P5.1A GameState replicator initialisiert"));
	}
}

void AWormGameMode::RestartPlayer(AController* NewPlayer)
{
	// P5.5 Fix: UE5.8 auto-spawn prevents duplicate pawn at PlayerStart (Z=304.35).
	// Instead, possess the active team worm directly (spawned by SpawnWormsAtPlayerStarts).
	if (ActiveWorm)
	{
		NewPlayer->Possess(ActiveWorm);
	}
}

// --- P5.1D: Hot-Seat + Online Hybrid-Modus ---

void AWormGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (!NewPlayer)
	{
		return;
	}

	// Track local controllers for hot-seat mode.
	if (NewPlayer->IsLocalPlayerController())
	{
		const int32 LocalIdx = LocalControllerCount;
		LocalControllerCount++;

		// Assign team based on hot-seat index (round-robin if shared team allowed).
		int32 AssignedTeam = 0;
		if (bIsHotSeatActive && ActiveScheme && ActiveScheme->bAllowSharedTeam)
		{
			// Shared team: all local controllers go to team 0.
			AssignedTeam = 0;
		}
		else if (bIsHotSeatActive)
		{
			// Separate teams: round-robin assignment.
			AssignedTeam = LocalIdx % MaxTeamCount;
		}

		AssignLocalControllerTeam(NewPlayer, AssignedTeam);
		LocalControllerTeamAssignments.Add(AssignedTeam);

		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Hot-Seat Controller assigned to Team %d (LocalIdx=%d, HotSeat=%d)"),
			AssignedTeam, LocalIdx, bIsHotSeatActive ? 1 : 0);
	}
}

void AWormGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	// Call parent implementation.
	Super::HandleStartingNewPlayer_Implementation(NewPlayer);

	// In hot-seat mode, ensure the player gets a proper pawn.
	if (bIsHotSeatActive && NewPlayer && NewPlayer->IsLocalPlayerController())
	{
		const int32 HotSeatIdx = GetHotSeatIndex(NewPlayer);
		if (HotSeatIdx >= 0 && HotSeatIdx < LocalControllerTeamAssignments.Num())
		{
			const int32 TeamIdx = LocalControllerTeamAssignments[HotSeatIdx];
			// Possess a worm from the assigned team queue.
			const TArray<TObjectPtr<AWormCharacter>>& Queue = GetTeamQueueByIndex(TeamIdx);
			if (Queue.Num() > 0 && Queue[0])
			{
				NewPlayer->Possess(Queue[0].Get());
				UE_LOG(LogTemp, Log, TEXT("WormGameMode: Hot-Seat Player possessed Worm from Team %d"),
					TeamIdx);
			}
		}
	}
}

void AWormGameMode::AssignLocalControllerTeam(APlayerController* PC, int32 TeamIndex)
{
	if (!PC)
	{
		return;
	}

	// Update PlayerState with the assigned team.
	AWormPlayerState* PS = GetWormPlayerState(PC);
	if (PS)
	{
		PS->TeamIndex = FMath::Clamp(TeamIndex, 0, MaxTeamCount - 1);
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: AssignLocalControllerTeam — %s -> Team %d"),
			*PC->GetName(), TeamIndex);
	}
}

int32 AWormGameMode::GetHotSeatIndex(APlayerController* PC) const
{
	if (!PC || !PC->IsLocalPlayerController())
	{
		return -1;
	}

	// Count how many local controllers were registered before this one.
	// We use the order of PlayerControllers in the world.
	int32 Index = 0;
	for (TActorIterator<AController> It(GetWorld()); It; ++It)
	{
		APlayerController* PCIter = Cast<APlayerController>(*It);
		if (PCIter && PCIter->IsLocalPlayerController())
		{
			if (PCIter == PC)
			{
				return Index;
			}
			++Index;
		}
	}
	return -1;
}

void AWormGameMode::PopulateWeaponPayloads()
{
	if (!PayloadRegistry)
	{
		return;
	}

	const FString WeaponsDir = FPaths::ProjectContentDir() / TEXT("Weapons");
	if (!FPlatformFileManager::Get().GetPlatformFile().DirectoryExists(*WeaponsDir))
	{
		return;
	}

	int32 ScannedCount = 0;
	int32 PopulatedCount = 0;

	FPlatformFileManager::Get().GetPlatformFile().IterateDirectory(*WeaponsDir,
		[this, &WeaponsDir, &ScannedCount, &PopulatedCount](const TCHAR* FileNameOrDirectory, bool bIsDirectory)
		{
			if (bIsDirectory)
			{
				return true;
			}

			const FString FileName(FileNameOrDirectory);
			if (FPaths::GetExtension(FileName) != TEXT("uasset"))
			{
				return true;
			}
			++ScannedCount;

			const FString BaseName = FPaths::GetBaseFilename(FileName);
			const FSoftObjectPath AssetPath(FString::Printf(TEXT("/Game/Weapons/%s.%s"), *BaseName, *BaseName));

			UWormWeaponDefinition* Definition = Cast<UWormWeaponDefinition>(AssetPath.TryLoad());
			if (!Definition || Definition->DefaultPayloadName.IsEmpty())
			{
				return true;
			}

			const int32 PayloadsBefore = Definition->OnDetonatePayloads.Num();
			Definition->EnsureDefaultPayload(*PayloadRegistry);
			if (Definition->OnDetonatePayloads.Num() > PayloadsBefore)
			{
				++PopulatedCount;
				UE_LOG(LogTemp, Log, TEXT("WormGameMode: Runtime-Payload '%s' fuer %s erzeugt"),
					*Definition->DefaultPayloadName, *BaseName);
			}
			return true;
		});

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: %d Waffen-Payload(s) zur Laufzeit befuellt (%d uasset-Dateien geprueft)"),
		PopulatedCount, ScannedCount);
}

void AWormGameMode::StartPlay()
{
	Super::StartPlay();

	// Root-Cause-Fix (WASD/Maus-Aim tot, 2026-12-15): AWormGameState erbt von AGameState,
	// dessen HandleBeginPlay() ein No-Op ist ("state machine tells world when to start").
	// AGameModeBase::StartPlay() (aufgerufen ueber Super) leitet daher KEIN NotifyBeginPlay()
	// weiter -> World->SetBegunPlay(true) wurde nie gerufen -> im StartPlay gespawnte
	// Actor (Wuermer) bekamen nie BeginPlay/Tick (POSTINIT-Log: TickEnabled=0 WorldBegunPlay=0).
	// Wir rufen NotifyBeginPlay() explizit auf, damit bBegunPlay=true gesetzt ist, BEVOR
	// Wuermer & Props gespawned werden (spawned-after-begunplay -> DispatchBeginPlay + Tick sofort).
	if (UWorld* World = GetWorld())
	{
		if (AWorldSettings* WorldSettings = World->GetWorldSettings())
		{
			WorldSettings->NotifyBeginPlay();
		}
	}

	// MainMenu-Map: nur Hintergrund-Insel, Lighting und MainMenuWidget (UIOnly + Cursor), kein Match-Loop.
	const FString CurrentMapName = GetWorld() ? GetWorld()->GetMapName() : FString();
	if (CurrentMapName.Contains(TEXT("MainMenu")))
	{
		SpawnVoxelIsland();
		SpawnLightingFallback();
		SpawnMainMenuWidget();
		return;
	}

	// P5.3: 2D-Modus — Wind nur in X-Richtung.
	if (bIs2DModeActive)
	{
		WindVelocity.Y = 0.0f;
	}

	SpawnVoxelIsland();
	SpawnLevelProps();
	SpawnWormsAtPlayerStarts();
	SetupTeamQueues();
	SpawnLightingFallback();

	// P5.2: Sudden Death Wasser-Plane initialisieren (bei KillZ).
	CurrentWaterZ = -500.0f; // KillZ default
	SpawnWaterPlane();

	// P2.4: Echtzeit-Modus — RealTimeBattle-State statt rundenbasierter Loop starten.
	if (bIsRealTimeModeActive)
	{
		bTurnActive = true;
		if (UWormTurnStateBase* RealTimeState = FindStateByTagName(TEXT("Worms.Turn.RealTimeBattle")))
		{
			TurnStateMachine->TransitionState(RealTimeState);
		}
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Echtzeit-Modus gestartet — alle Spieler agieren gleichzeitig"));
	}
	else
	{
		StartNextTurn();
	}

	// HUD erst NACH PossessNextWorm + TurnStateMachine->Aim spawnen (initiale Werte gefüllt).
	SpawnHUDForLocalPlayer();

	// Explizit GameOnly-Input setzen (MainMenu-UIOnly darf nicht auf TestIsland bestehen bleiben).
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		PC->SetShowMouseCursor(false);
		PC->SetInputMode(FInputModeGameOnly());
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
		if (ActiveWorm)
		{
			PC->Possess(ActiveWorm);
			PC->SetViewTargetWithBlend(ActiveWorm, 0.25f, EViewTargetBlendFunction::VTBlend_Cubic);
		}
	}
}

void AWormGameMode::SpawnHUDForLocalPlayer()
{
	// Paket E: HUD nur im echten Spiel (kein Commandlet) und nur bei lokalem Controller.
	if (IsRunningCommandlet() || !GetWorld())
	{
		return;
	}

	APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
	if (!LocalPC || !LocalPC->IsLocalController())
	{
		return;
	}

	// Fallback: C++-Klasse wenn keine Blueprint-Klasse gesetzt.
	UClass* HUDWidgetClass = DefaultHUDWidgetClass ? *DefaultHUDWidgetClass : UWormHUDWidget::StaticClass();
	UWormHUDWidget* HUD = CreateWidget<UWormHUDWidget>(LocalPC, HUDWidgetClass);
	if (!HUD)
	{
		UE_LOG(LogTemp, Warning, TEXT("WormGameMode: HUD-Widget konnte nicht erzeugt werden"));
		return;
	}

	HUD->AddToViewport(10);
	HUD->BindToGameMode(this);
	HUDWidgetInstance = HUD;

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: HUD gespawned und gebunden"));
}

void AWormGameMode::SpawnMainMenuWidget()
{
	// P1.2: MainMenuWidget nur im echten Spiel (kein Commandlet) und nur bei lokalem Controller.
	if (IsRunningCommandlet() || !GetWorld())
	{
		return;
	}

	APlayerController* LocalPC = GetWorld()->GetFirstPlayerController();
	if (!LocalPC || !LocalPC->IsLocalController())
	{
		return;
	}

	UClass* MenuClass = DefaultMainMenuWidgetClass ? *DefaultMainMenuWidgetClass : UWormMainMenuWidget::StaticClass();
	UWormMainMenuWidget* MainMenu = CreateWidget<UWormMainMenuWidget>(LocalPC, MenuClass);
	if (!MainMenu)
	{
		UE_LOG(LogTemp, Warning, TEXT("WormGameMode: MainMenuWidget konnte nicht erzeugt werden"));
		return;
	}

	MainMenu->AddToViewport(20);
	MainMenuWidgetInstance = MainMenu;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(MainMenu->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	LocalPC->SetInputMode(InputMode);
	LocalPC->bShowMouseCursor = true;

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: MainMenuWidget gespawned (UIOnly + Cursor aktiv)"));
}

void AWormGameMode::SpawnVoxelIsland()
{
	AWormVoxelWorld* VoxelWorld = nullptr;

	// Prüfen, ob ein AWormVoxelWorld bereits im Level platziert ist.
	for (TActorIterator<AWormVoxelWorld> It(GetWorld()); It; ++It)
	{
		VoxelWorld = *It;
		break;
	}

	if (VoxelWorld)
	{
		VoxelWorldActor = VoxelWorld;
		if (!VoxelWorld->GetChunkSpatialHash().IsEmpty())
		{
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Voxel-Welt existiert bereits mit %d Chunks — Init uebersprungen"),
				VoxelWorld->GetChunkSpatialHash().Num());
			return;
		}
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Vorplatzierte Voxel-Welt hat 0 Chunks — initialisiere jetzt"));
	}
	else
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		VoxelWorld = GetWorld()->SpawnActor<AWormVoxelWorld>(
			FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (!VoxelWorld)
		{
			UE_LOG(LogTemp, Error, TEXT("WormGameMode: Voxel-Welt konnte nicht gespawnt werden"));
			return;
		}
		VoxelWorldActor = VoxelWorld;
	}

	// P5.1A: Insel-Seed aus Scheme übernehmen (für deterministische Replikation).
	if (ActiveScheme)
	{
		VoxelWorld->IslandSeed = ActiveScheme->IslandSeed;
	}

	VoxelWorld->InitializeWorld([this](const FIntVector& /*ChunkIndex*/, UWormVoxelChunkComponent& Chunk)
	{
		WormsIsland::FWormIslandParams IslandParams;

		// P2.3: Level-Parameter aus Scheme übernehmen.
		if (ActiveScheme)
		{
			IslandParams.IslandType = ActiveScheme->IslandType;
			IslandParams.FortressFloors = ActiveScheme->FortressFloors;
			IslandParams.SteelBeamDensity = ActiveScheme->SteelBeamDensity;
			IslandParams.ShaftWidth = ActiveScheme->ShaftWidth;
			IslandParams.ExplosiveBarrelsPerFloor = ActiveScheme->ExplosiveBarrelsPerFloor;
			IslandParams.LavaHeight = ActiveScheme->LavaHeight;
			IslandParams.ObsidianArchDensity = ActiveScheme->ObsidianArchDensity;
			IslandParams.WindGustStrength = ActiveScheme->WindGustStrength;
			IslandParams.LavaRisePerTurn = ActiveScheme->LavaRisePerTurn;

			// P2.3 Level 1: Sunbleached Atoll (Archipel-Parameter).
			IslandParams.IslandCount = ActiveScheme->IslandCount;
			IslandParams.IslandSpacing = ActiveScheme->IslandSpacing;
			IslandParams.HeightVariance = ActiveScheme->HeightVariance;
			IslandParams.PalmDensity = ActiveScheme->PalmDensity;
			IslandParams.BridgeCount = ActiveScheme->BridgeCount;
		}

		// P5.3: 2D-Modus — schmale Querschnittsinsel (begrenzte Y-Tiefe).
		if (bIs2DModeActive)
		{
			const float PlaneYVal = ActiveScheme ? ActiveScheme->PlaneY : 0.0f;
			const float YHalfWidth = 200.0f; // ±200 cm um PlaneY

			// Y-Tiefe begrenzen: Dichte auf Luft (2.0) setzen außerhalb [PlaneY-200, PlaneY+200].
			const TFunctionRef<float(const FVector&)> DensityFunc =
				[&IslandParams, PlaneYVal, YHalfWidth](const FVector& WorldPos)
				{
					const float BaseDensity = WormsIsland::EvalIslandDensity(WorldPos, IslandParams);
					if (FMath::Abs(WorldPos.Y - PlaneYVal) > YHalfWidth)
					{
						return 2.0f; // Definitiv Luft.
					}
					return BaseDensity;
				};

			const TFunctionRef<int32(const FVector&)> MaterialFunc =
				[&IslandParams](const FVector& WorldPos)
				{
					return WormsIsland::EvalIslandMaterialId(WorldPos, IslandParams);
				};

			Chunk.InitializeFromDensityFunction(DensityFunc, &MaterialFunc);
		}
		else
		{
			// 3D-Standard: Volle Insel.
			const TFunctionRef<int32(const FVector&)> MaterialFunc =
				[&IslandParams](const FVector& WorldPos)
				{
					return WormsIsland::EvalIslandMaterialId(WorldPos, IslandParams);
				};
			Chunk.InitializeFromDensityFunction(
				[&IslandParams](const FVector& WorldPos)
				{
					return WormsIsland::EvalIslandDensity(WorldPos, IslandParams);
				},
				&MaterialFunc);
		}
	});

	// P5.1A: Insel-Seed + (leere) Krater-History an Clients synchronisieren.
	SyncVoxelWorldState();

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Voxel-Insel initialisiert (%dx%dx%d Chunks)"),
		VoxelWorld->ChunkGridDimensions.X, VoxelWorld->ChunkGridDimensions.Y, VoxelWorld->ChunkGridDimensions.Z);
}

void AWormGameMode::SpawnLevelProps()
{
	if (!VoxelWorldActor || !ActiveScheme)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	const int32 DimsX = VoxelWorldActor->ChunkGridDimensions.X;
	const int32 DimsY = VoxelWorldActor->ChunkGridDimensions.Y;
	const int32 DimsZ = VoxelWorldActor->ChunkGridDimensions.Z;
	const FIntVector Half(DimsX / 2, DimsY / 2, DimsZ / 2);

	int32 PropCount = 0;

	for (int32 Z = 0; Z < DimsZ; ++Z)
	{
		for (int32 Y = 0; Y < DimsY; ++Y)
		{
			for (int32 X = 0; X < DimsX; ++X)
			{
				const FIntVector ChunkIdx(X - Half.X, Y - Half.Y, Z - Half.Z);
				UWormVoxelChunkComponent* Chunk = VoxelWorldActor->GetChunkAtIndex(ChunkIdx);
				if (!Chunk)
				{
					continue;
				}

				const TArray<int32>& MatField = Chunk->GetMaterialIdField();
				const int32 ChunkSize = WormsVoxel::ChunkSize;

				for (int32 LZ = 0; LZ < ChunkSize; ++LZ)
				{
					for (int32 LY = 0; LY < ChunkSize; ++LY)
					{
						for (int32 LX = 0; LX < ChunkSize; ++LX)
						{
							const int32 FieldIdx = Chunk->FieldIndex(LX, LY, LZ);
							if (!MatField.IsValidIndex(FieldIdx))
							{
								continue;
							}

							const int32 MatId = MatField[FieldIdx];
							const FVector WorldPos = Chunk->LocalVoxelToWorld(LX, LY, LZ);

							// Palm (5) → OilBarrel prop (Platzhalter-Mesh, explodiert bei Schaden).
							if (MatId == 5)
							{
								AWormDestructibleProp* Prop = GetWorld()->SpawnActor<AWormDestructibleProp>(
									AWormDestructibleProp::StaticClass(), WorldPos, FRotator::ZeroRotator, SpawnParams);
								if (Prop)
								{
									Prop->PropType = EPropType::OilBarrel;
									Prop->ExplosionDamage = 30.0f;
									Prop->ExplosionRadius = 200.0f;
									LevelProps.Add(Prop);
									++PropCount;
								}
							}
							// Barrel (7) → OilBarrel prop (Level 2).
							else if (MatId == 7)
							{
								AWormDestructibleProp* Prop = GetWorld()->SpawnActor<AWormDestructibleProp>(
									AWormDestructibleProp::StaticClass(), WorldPos, FRotator::ZeroRotator, SpawnParams);
								if (Prop)
								{
									Prop->PropType = EPropType::OilBarrel;
									Prop->ExplosionDamage = 50.0f;
									Prop->ExplosionRadius = 300.0f;
									LevelProps.Add(Prop);
									++PropCount;
								}
							}
						}
					}
				}
			}
		}
	}

	// Brücken zwischen Inseln (Level 1: BridgeCount > 0).
	SpawnBridgeProps();

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: %d Level-Props gespawnt (Palm/Barrel/Bruecke)"), PropCount);
}

void AWormGameMode::SpawnBridgeProps()
{
	if (!VoxelWorldActor || !ActiveScheme || ActiveScheme->BridgeCount <= 0)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Insel-Zentren entlang X-Achse (wie im Generator).
	const int32 IslandCount = ActiveScheme->IslandCount;
	if (IslandCount < 2)
	{
		return;
	}

	const float Spacing = ActiveScheme->IslandSpacing;
	const int32 BridgesToSpawn = FMath::Min(ActiveScheme->BridgeCount, IslandCount - 1);

	for (int32 i = 0; i < BridgesToSpawn; ++i)
	{
		// Mitte zwischen Insel i und i+1.
		const float CenterX = (i - (IslandCount - 1) * 0.5f + 0.5f) * Spacing;
		const float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(CenterX, 0.0f, WormsIsland::FWormIslandParams());
		const FVector BridgePos(CenterX, 0.0f, FMath::Max(SurfaceZ, 100.0f));

		// Bruecke = SupplyCrate (Platzhalter; kein dedicated Bridge-Prop-Typ).
		AWormDestructibleProp* Bridge = GetWorld()->SpawnActor<AWormDestructibleProp>(
			AWormDestructibleProp::StaticClass(), BridgePos, FRotator::ZeroRotator, SpawnParams);
		if (Bridge)
		{
			Bridge->PropType = EPropType::SupplyCrate;
			Bridge->ExplosionDamage = 0.0f;
			Bridge->ExplosionRadius = 0.0f;
			LevelProps.Add(Bridge);
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Bruecke %d bei (%.0f, %.0f, %.0f)"), i, CenterX, 0.0f, BridgePos.Z);
		}
	}
}

void AWormGameMode::TriggerWindGust()
{
	if (!ActiveScheme || ActiveScheme->WindGustStrength <= 0.0f)
	{
		return;
	}

	WindGustStrength = ActiveScheme->WindGustStrength;
	WindGustTimer = 3.0f; // 3 Sekunden Starkwind, dann Abklingen.

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Windstoß! Stärke %.0f cm/s"), WindGustStrength);
}

void AWormGameMode::RaiseLavaLevel()
{
	if (!ActiveScheme || ActiveScheme->IslandType != 2)
	{
		return;
	}

	CurrentLavaZ += ActiveScheme->LavaRisePerTurn;

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Lava-Anstieg (Level 3 Sudden Death) — Pegel jetzt %.0f cm"), CurrentLavaZ);

	// Alle Würmer unter dem Lava-Pegel eliminieren (alle Teams).
	for (int32 TeamIdx = 0; TeamIdx < MaxTeamCount; ++TeamIdx)
	{
		for (const TObjectPtr<AWormCharacter>& Worm : GetTeamQueueByIndex(TeamIdx))
		{
			if (Worm && Worm->GetActorLocation().Z < CurrentLavaZ)
			{
				Worm->ApplyDamage(9999.0f, this);
			}
		}
	}
}

void AWormGameMode::SpawnLightingFallback()
{
	// P5.1: Black-screen fix — ensure DirectionalLight + SkyLight exist for scene illumination.
	// If the map was created before lights were added (or in headless mode), spawn them at runtime.
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	bool bHasDirectionalLight = false;
	bool bHasSkyLight = false;
	bool bHasAtmosphere = false;

	int32 DirLightCount = 0;
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		ADirectionalLight* ExistingLight = *It;
		if (!ExistingLight)
		{
			continue;
		}
		++DirLightCount;
		if (DirLightCount == 1)
		{
			bHasDirectionalLight = true;
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(ExistingLight->GetLightComponent()))
			{
				DLC->ForwardShadingPriority = 1;
				if (DLC->Intensity < 5.0f)
				{
					DLC->SetIntensity(10.0f);
				}
			}
		}
		else
		{
			// Doppelte DirectionalLights entfernen, um "Multiple directional lights are competing" zu vermeiden.
			ExistingLight->Destroy();
		}
	}

	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		bHasSkyLight = true;
		break;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->FindComponentByClass<USkyAtmosphereComponent>())
		{
			bHasAtmosphere = true;
			break;
		}
	}

	if (!bHasDirectionalLight)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ADirectionalLight* Light = World->SpawnActor<ADirectionalLight>(
			FVector(0.0f, 0.0f, 1000.0f), FRotator(-50.0f, 0.0f, 0.0f), SpawnParams);
		if (Light)
		{
			if (UDirectionalLightComponent* DLC = Cast<UDirectionalLightComponent>(Light->GetLightComponent()))
			{
				DLC->ForwardShadingPriority = 1;
				DLC->SetIntensity(10.0f);
			}
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: DirectionalLight Fallback gespawnt (Intensity=10, Pitch=-50)"));
		}
	}

	if (!bHasSkyLight)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ASkyLight* SkyLight = World->SpawnActor<ASkyLight>(
			FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (SkyLight)
		{
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: SkyLight Fallback gespawnt"));
		}
	}

	if (!bHasAtmosphere)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AActor* AtmosphereActor = World->SpawnActor<AActor>(
			FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (AtmosphereActor)
		{
			USkyAtmosphereComponent* AtmosphereComp = NewObject<USkyAtmosphereComponent>(AtmosphereActor);
			AtmosphereComp->RegisterComponent();
			AtmosphereComp->AttachToComponent(AtmosphereActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);

			UE_LOG(LogTemp, Log, TEXT("WormGameMode: SkyAtmosphere Fallback (Component) auf Actor 'AtmosphereFallback' gespawnt"));
		}
	}
}

void AWormGameMode::SpawnWormsAtPlayerStarts()
{
	int32 NextTeamIndex = 0;
	TArray<FVector> UsedSpawnLocations;

	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		const APlayerStart* Start = *It;
		if (!Start)
		{
			continue;
		}

		// Oberkante analytisch bestimmen: async Meshing ist zu StartPlay-Zeit noch nicht fertig
		// (5.8: ActorLocation/ActorRotation sind gekapselt, nur Getter offen)
		FVector StartLocation = Start->GetActorLocation();

		// Tournament: randomisierte Spawn-Verteilung oder Team-Cluster.
		if (bTournamentRandomSpawn)
		{
			// Zufällige Position innerhalb des Inselbereichs (-1200..1200 X, -600..600 Y).
			StartLocation.X = FMath::FRandRange(-1200.0f, 1200.0f);
			StartLocation.Y = FMath::FRandRange(-600.0f, 600.0f);
			StartLocation.Z = FMath::Max(StartLocation.Z, 200.0f);
		}
		else
		{
			// Team-Verteilung: runde Team-Indizes zu (0, 1, ..., MaxTeamCount-1).
			const int32 TeamSign = (NextTeamIndex < MaxTeamCount / 2) ? -1.0f : 1.0f;
			const int32 TeamSlot = UsedSpawnLocations.Num() / MaxTeamCount;
			StartLocation.X = TeamSign * (600.0f + TeamSlot * 250.0f);
			StartLocation.Y = (TeamSlot % 2 == 0) ? 0.0f : 150.0f;
			StartLocation.Z = FMath::Max(StartLocation.Z, 200.0f);
		}

		const WormsIsland::FWormIslandParams IslandParams;
		const float CapsuleHalfHeight = 96.0f;
		float SurfaceZ = WormsIsland::EvalIslandSurfaceHeight(StartLocation.X, StartLocation.Y, IslandParams);
		FHitResult GroundHit;
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(WormSpawnTrace), false);
		if (GetWorld()->LineTraceSingleByChannel(
			GroundHit,
			FVector(StartLocation.X, StartLocation.Y, 3000.0f),
			FVector(StartLocation.X, StartLocation.Y, -1000.0f),
			ECC_Visibility,
			TraceParams))
		{
			SurfaceZ = GroundHit.ImpactPoint.Z;
		}
		const float SafeSpawnZ = SurfaceZ + CapsuleHalfHeight + 15.0f;
		const FVector SpawnLocation(StartLocation.X, StartLocation.Y, FMath::Max(SafeSpawnZ, CapsuleHalfHeight + 15.0f));
		UsedSpawnLocations.Add(SpawnLocation);

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AWormCharacter* Worm = GetWorld()->SpawnActor<AWormCharacter>(
			AWormCharacter::StaticClass(), SpawnLocation, Start->GetActorRotation(), SpawnParams);
		if (Worm)
		{
			Worm->TeamIndex = NextTeamIndex;
			NextTeamIndex = (NextTeamIndex + 1) % MaxTeamCount;

			// Manueller Ground-Snap: Wurm nach unten trace, bis Kapsel auf Boden steht.
			// CharacterMovementComponent FindFloor() erkennt Voxel-Terrain nicht (FloorDist=47.4),
			// deshalb explizit snapen, damit Wurm nicht in der Luft steht.
			FHitResult SnapHit;
			FCollisionQueryParams SnapParams(SCENE_QUERY_STAT(WormSnapTrace), false, Worm);
			const FVector TraceStart(SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z + 500.0f);
			const FVector TraceEnd(SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z - 1000.0f);
			if (GetWorld()->LineTraceSingleByChannel(SnapHit, TraceStart, TraceEnd, ECC_Visibility, SnapParams))
			{
				const float SnapZ = SnapHit.ImpactPoint.Z + CapsuleHalfHeight + 5.0f;
				Worm->SetActorLocation(FVector(SpawnLocation.X, SpawnLocation.Y, SnapZ), false, nullptr, ETeleportType::TeleportPhysics);
				UE_LOG(LogTemp, Log, TEXT("WormGameMode: Wurm Team %d auf Boden gesnappt — Z=%.1f (SurfaceZ=%.1f)"),
					Worm->TeamIndex, SnapZ, SnapHit.ImpactPoint.Z);
			}

			// Scheme values onto the worm (fall damage multiplier, gravity scale)
			if (ActiveScheme)
			{
				Worm->FallDamageMultiplier = ActiveScheme->FallDamageMultiplier;
				Worm->GetCharacterMovement()->GravityScale = ActiveScheme->GravityScale;

				// P5.3: 2D-Modus an Wurm propagieren.
				if (ActiveScheme->bIs2DMode)
				{
					Worm->PlaneY = ActiveScheme->PlaneY;
					Worm->Set2DModeEnabled(true);
				}
			}

			// Wire elimination: remove from team queues + abort turn if active
			Worm->OnDeath.AddDynamic(this, &AWormGameMode::HandleWormEliminated);
			Worm->OnFallDamage.AddDynamic(this, &AWormGameMode::HandleWormFallDamage);

			// Register in team queue (SpawnWormsAtPlayerStarts runs before SetupTeamQueues in StartPlay,
			// but RegisterWorm here keeps the queue wiring explicit and testable in isolation)
			RegisterWorm(Worm, Worm->TeamIndex);

			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Wurf Team %d bei (%.0f, %.0f, %.0f) gespawnt"),
				Worm->TeamIndex, SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z);
		}
	}
}

void AWormGameMode::SetupTeamQueues()
{
	for (int32 i = 0; i < MaxTeamCount; ++i)
	{
		GetTeamQueueByIndex(i).Reset();
	}

	for (TActorIterator<AWormCharacter> It(GetWorld()); It; ++It)
	{
		AWormCharacter* Worm = *It;
		if (Worm)
		{
			int32 TeamIdx = FMath::Clamp(Worm->TeamIndex, 0, MaxTeamCount - 1);
			GetTeamQueueByIndex(TeamIdx).Add(Worm);
		}
	}
}

void AWormGameMode::RegisterWorm(AWormCharacter* Worm, int32 InTeamIndex)
{
	if (!Worm)
	{
		return;
	}

	Worm->TeamIndex = InTeamIndex;
	GetTeamQueueByIndex(InTeamIndex).Add(Worm);
}

void AWormGameMode::RemoveWormFromQueue(AWormCharacter* Worm)
{
	if (!Worm)
	{
		return;
	}

	for (int32 TeamIdx = 0; TeamIdx < MaxTeamCount; ++TeamIdx)
	{
		GetTeamQueueByIndex(TeamIdx).RemoveAll([Worm](const TObjectPtr<AWormCharacter>& W) { return W.Get() == Worm; });
	}

	if (ActiveWorm.Get() == Worm)
	{
		ActiveWorm = nullptr;
	}

	if (AreAllWormsEliminated())
	{
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Alle Wuermer eliminiert — Match beendet"));
		bTurnActive = false;
	}
}

bool AWormGameMode::AreAllWormsEliminated() const
{
	for (int32 TeamIdx = 0; TeamIdx < MaxTeamCount; ++TeamIdx)
	{
		if (!GetTeamQueueByIndex(TeamIdx).IsEmpty())
		{
			return false;
		}
	}
	return true;
}

void AWormGameMode::AbortActiveTurn()
{
	if (!bTurnActive)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Aktiver Zug abgebrochen (Fallschaden/Eliminierung)"));
	AdvanceToResolve();
	AdvanceToTurnEnd();
	PossessNextWorm();
	StartTurnCycle();
}

void AWormGameMode::HandleWormEliminated(AWormCharacter* DeadWorm)
{
	if (!DeadWorm)
	{
		return;
	}

	// Determine if the death was environmental (no direct attacker).
	AActor* Killer = DeadWorm->LastDamager;
	AWormCharacter* KillerWorm = Killer ? Cast<AWormCharacter>(Killer) : nullptr;
	const bool bIsEnvironmental = (Killer == nullptr || KillerWorm == nullptr);

	// Record the kill for multi-kill window tracking.
	if (KillerWorm && !bIsEnvironmental)
	{
		RecordKill(KillerWorm, DeadWorm);
	}

	const bool bWasActive = (ActiveWorm.Get() == DeadWorm);
	RemoveWormFromQueue(DeadWorm);

	// Check if this kill warrants a killcam trigger.
	CheckKillcamTrigger(KillerWorm, DeadWorm, bIsEnvironmental);

	if (bTurnActive && bWasActive)
	{
		AbortActiveTurn();
	}
}

void AWormGameMode::HandleWormFallDamage(float DamageAmount, AActor* DamageCauser)
{
	AWormCharacter* HurtWorm = Cast<AWormCharacter>(DamageCauser);
	if (HurtWorm && HurtWorm == ActiveWorm.Get())
	{
		AbortActiveTurn();
	}
}

UWormTurnStateBase* AWormGameMode::FindStateByTagName(const TCHAR* TagName) const
{
	return TurnStateMachine ? TurnStateMachine->FindStateByTag(FGameplayTag::RequestGameplayTag(TagName)) : nullptr;
}

void AWormGameMode::StartTurnCycle()
{
	bShotFired = false;
	bTurnActive = true;
	TurnTimeRemaining = ActiveScheme ? ActiveScheme->TurnTimeSeconds : 45.0f;

	// Tournament: Turn-Limit prüfen → Match-Ende erzwingen.
	if (TournamentMaxTurnLimit > 0 && CompletedTurnCount >= TournamentMaxTurnLimit)
	{
		bTournamentTurnLimitReached = true;
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Tournament Turn-Limit erreicht (%d/%d) — Match-Ende"),
			CompletedTurnCount, TournamentMaxTurnLimit);
		SyncGameStateMatchResult(-1); // -1 = Unentschieden bei Turn-Limit
		return;
	}

	// P5.2: Zug-Zähler hochzählen und Sudden Death prüfen.
	++CompletedTurnCount;

	// Tournament: Sudden-Death-Grace — verzögere Wasseranstieg um GraceTurns.
	const int32 EffectiveSDBoundary = ActiveScheme
		? ActiveScheme->SuddenDeathTurnThreshold + ActiveScheme->SuddenDeathGraceTurns
		: 0;
	if (ActiveScheme && CompletedTurnCount >= EffectiveSDBoundary)
	{
		RaiseWaterLevel();

		// Level 3: Lava-Anstieg zusätzlich zum Wasser.
		if (ActiveScheme && ActiveScheme->IslandType == 2)
		{
			RaiseLavaLevel();
		}

		// Tournament: Wasser-Eliminierung nur wenn Grace abgelaufen.
		if (ShouldEliminateForWater())
		{
			for (int32 TeamIdx = 0; TeamIdx < MaxTeamCount; ++TeamIdx)
			{
				for (const TObjectPtr<AWormCharacter>& Worm : GetTeamQueueByIndex(TeamIdx))
				{
					if (Worm && Worm->GetActorLocation().Z < CurrentWaterZ)
					{
						Worm->ApplyDamage(9999.0f, this);
					}
				}
			}
		}
	}

	if (UWormTurnStateBase* StartState = FindStateByTagName(TEXT("Worms.Turn.TurnStart")))
	{
		TurnStateMachine->TransitionState(StartState);
	}

	// P5.2: Airdrop-Crate mit konfigurierbarer Wahrscheinlichkeit spawnen.
	const float CrateSpawnChance = 0.3f; // 30% Chance pro Turn
	if (FMath::FRand() < CrateSpawnChance)
	{
		SpawnCrateForCurrentTurn();
	}

	// TurnStart ist ein kurzer Uebergang: direkt in PlayerControl (Aim)
	AdvanceToPlayerControl();

	if (ActiveWorm)
	{
		ActiveWorm->RefreshTurnInputGating();
	}

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: StartTurnCycle -> PhaseTag=%s | ActiveWorm=%s"),
		*GetCurrentPhaseTag().ToString(),
		ActiveWorm ? *ActiveWorm->GetName() : TEXT("None"));

	// P5.1A: Sync turn state to replicated GameState.
	SyncGameStateTurnState();
	SyncGameStateTeamCounts();
}

void AWormGameMode::StartNextTurn()
{
	PossessNextWorm();
	StartTurnCycle();
}

// --- Section E: Server-side Anti-Cheat Validation ---

bool AWormGameMode::IsWormTurnOwner(AWormCharacter* Worm) const
{
	return Worm && ActiveWorm && Worm == ActiveWorm;
}

bool AWormGameMode::IsRetreatPhase() const
{
	return GetCurrentPhaseTag().MatchesTag(Worms_Turn_Retreat);
}

bool AWormGameMode::CanFireWeapon(AWormCharacter* Worm) const
{
	// Server-only: validate turn ownership.
	if (!IsWormTurnOwner(Worm))
	{
		return false;
	}

	// Retreat phase: weapon lockout.
	if (IsRetreatPhase())
	{
		return false;
	}

	// Ammo check.
	int32 Ammo = GetAmmoCount(Worm);
	if (Ammo == 0)
	{
		return false;
	}

	return true;
}

bool AWormGameMode::ValidateAndFire(AWormCharacter* Worm, const FVector& StartLocation, const FVector& Direction, float ChargePower)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (!CanFireWeapon(Worm))
	{
		return false;
	}

	// Cooldown check (real-time mode).
	if (bIsRealTimeModeActive)
	{
		float* CooldownEnd = WeaponCooldownByWorm.Find(Worm);
		if (CooldownEnd && GetWorld()->TimeSeconds < *CooldownEnd)
		{
			return false;
		}
	}

	// Clamp charge power to valid range [0.1, 1.0].
	ChargePower = FMath::Clamp(ChargePower, 0.1f, 1.0f);

	// Consume ammo.
	ConsumeAmmo(Worm);

	// Fire through the selected weapon tool if available.
	if (AWormWeaponToolBase* Weapon = Worm->GetSelectedWeaponPublic())
	{
		Weapon->Fire(StartLocation, Direction, ChargePower);
	}

	return true;
}

void AWormGameMode::NotifyShotFired()
{
	bShotFired = true;
	AdvanceToRetreat();
}

void AWormGameMode::ForceResolveAndEndTurn()
{
	AdvanceToResolve();
	AdvanceToTurnEnd();
	PossessNextWorm();
}

void AWormGameMode::EndCurrentTurn()
{
	AdvanceToResolve();
	AdvanceToTurnEnd();
}

void AWormGameMode::AdvanceToPlayerControl()
{
	if (UWormTurnStateBase* AimState = FindStateByTagName(TEXT("Worms.Turn.Aim")))
	{
		TurnStateMachine->TransitionState(AimState);
	}
}

void AWormGameMode::AdvanceToRetreat()
{
	if (UWormTurnStateBase* RetreatState = FindStateByTagName(TEXT("Worms.Turn.Retreat")))
	{
		TurnStateMachine->TransitionState(RetreatState);
	}
}

bool AWormGameMode::IsSuddenDeathActive() const
{
	if (!ActiveScheme)
	{
		return false;
	}
	// Tournament: Grace turns verschieben den Sudden-Death-Schwellwert.
	const int32 EffectiveThreshold = ActiveScheme->SuddenDeathTurnThreshold
		+ (bTournamentSuddenDeathGrace ? ActiveScheme->SuddenDeathGraceTurns : 0);
	return CompletedTurnCount >= EffectiveThreshold;
}

void AWormGameMode::RaiseWaterLevel()
{
	if (!ActiveScheme || !IsSuddenDeathActive())
	{
		return;
	}

	CurrentWaterZ += ActiveScheme->WaterRisePerTurn;

	// Wasser-Plane visuell aktualisieren.
	if (WaterPlaneActor)
	{
		WaterPlaneActor->SetActorLocation(FVector(0.0f, 0.0f, CurrentWaterZ));
	}

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Sudden Death aktiv — Wasserpegel jetzt %.0f cm"), CurrentWaterZ);
}

bool AWormGameMode::ShouldApplyMetaPerks() const
{
	return !bTournamentMetaPerksDisabled;
}

bool AWormGameMode::ShouldEliminateForWater() const
{
	// If no grace turns configured, always eliminate during sudden death.
	if (!bTournamentSuddenDeathGrace || !ActiveScheme)
	{
		return IsSuddenDeathActive();
	}

	// Grace period: don't eliminate until threshold + grace turns have passed.
	const int32 EffectiveBoundary = ActiveScheme->SuddenDeathTurnThreshold + ActiveScheme->SuddenDeathGraceTurns;
	return CompletedTurnCount >= EffectiveBoundary;
}

bool AWormGameMode::IsTurnLimitReached() const
{
	return TournamentMaxTurnLimit > 0 && CompletedTurnCount >= TournamentMaxTurnLimit;
}

void AWormGameMode::AdvanceToResolve()
{
	// Paket E: Fokus-Kamera auf erstes aktives Projektil (falls vorhanden).
	if (!ActiveProjectiles.IsEmpty())
	{
		CameraFollowProjectile = ActiveProjectiles[0];
		FocusCameraOnProjectile();
	}

	if (UWormTurnStateBase* ResolveState = FindStateByTagName(TEXT("Worms.Turn.PostActionResolve")))
	{
		TurnStateMachine->TransitionState(ResolveState);
	}
}

void AWormGameMode::AdvanceToTurnEnd()
{
	bTurnActive = false;

	if (UWormTurnStateBase* EndState = FindStateByTagName(TEXT("Worms.Turn.TurnEnd")))
	{
		TurnStateMachine->TransitionState(EndState);
	}

	OnTurnEnded.Broadcast();
}

void AWormGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (TurnStateMachine)
	{
		TurnStateMachine->TickComponent(DeltaSeconds, LEVELTICK_All, nullptr);
	}

	// P2.3: Windböen-Timer (Level 3: plötzliche Windstöße) — läuft auch außerhalb des Zugs.
	if (ActiveScheme && ActiveScheme->IslandType == 2 && ActiveScheme->WindGustStrength > 0.0f)
	{
		if (WindGustStrength > 0.0f)
		{
			WindGustTimer -= DeltaSeconds;
			if (WindGustTimer <= 0.0f)
			{
				WindGustStrength = 0.0f; // Abklingen.
			}
		}
		else if (FMath::FRand() < 0.02f)
		{
			TriggerWindGust();
		}
	}

	// P2.4: Echtzeit-Modus — Match-Timer + Sudden-Death.
	if (bIsRealTimeModeActive && ActiveScheme)
	{
		RealTimeMatchTimeRemaining -= DeltaSeconds;
		RealTimeSuddenDeathTimeRemaining -= DeltaSeconds;

		// Sudden-Death im Echtzeit-Modus: Wasser steigt schneller.
		if (RealTimeSuddenDeathTimeRemaining <= 0.0f && !bRealTimeSuddenDeathActive)
		{
			bRealTimeSuddenDeathActive = true;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Echtzeit-Modus Sudden-Death aktiv"));
		}
		if (bRealTimeSuddenDeathActive)
		{
			// Wasser steigt alle 2 Sekunden um 100cm (statt pro Turn).
			static float WaterRiseAccumulator = 0.0f;
			WaterRiseAccumulator += DeltaSeconds;
			if (WaterRiseAccumulator >= 2.0f)
			{
				WaterRiseAccumulator = 0.0f;
				CurrentWaterZ += 100.0f;
				if (WaterPlaneActor)
				{
					WaterPlaneActor->SetActorLocation(FVector(0.0f, 0.0f, CurrentWaterZ));
				}
			}
		}

		// Match-Ende prüfen.
		if (RealTimeMatchTimeRemaining <= 0.0f)
		{
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Echtzeit-Match vorbei"));
			// TODO: Match-Ende-Logik (Sieger bestimmen, etc.)
		}

		return; // Kein rundenbasierter Timer im Echtzeit-Modus.
	}

	if (!bTurnActive)
	{
		return;
	}

	TurnTimeRemaining -= DeltaSeconds;
	if (TurnTimeRemaining <= 0.0f)
	{
		AdvanceToResolve();
		AdvanceToTurnEnd();
		PossessNextWorm();
		StartTurnCycle();
	}
}

void AWormGameMode::PossessNextWorm()
{
	const TArray<TObjectPtr<AWormCharacter>>& CurrentTeam = GetTeamQueueByIndex(CurrentTeamIndex);

	if (CurrentTeam.IsEmpty())
	{
		return;
	}

	if (CurrentWormIndex >= CurrentTeam.Num())
	{
		CurrentWormIndex = 0;
		CurrentTeamIndex = (CurrentTeamIndex + 1) % MaxTeamCount;
	}

	const TArray<TObjectPtr<AWormCharacter>>& UpdatedTeam = GetTeamQueueByIndex(CurrentTeamIndex);

	if (UpdatedTeam.IsValidIndex(CurrentWormIndex))
	{
		AWormCharacter* NextWorm = UpdatedTeam[CurrentWormIndex].Get();
		if (NextWorm)
		{
			// Paket E: Hot-Seat — alter Wurm verlässt den Aim-Modus (Kamera-Reset),
			// neuer Wurm bekommt den Controller + sanften ViewTarget-Blend.
			if (ActiveWorm.Get() && ActiveWorm.Get() != NextWorm)
			{
				ActiveWorm->ResetAimMode();
			}

			// RestartPlayer override: kein Auto-Spawn, direkt possessen.
			APlayerController* PC = GetWorld()->GetFirstPlayerController();
			if (PC && PC->IsLocalController())
			{
				PC->SetViewTargetWithBlend(NextWorm, 0.25f, EViewTargetBlendFunction::VTBlend_Cubic);
				PC->Possess(NextWorm);
				PC->SetShowMouseCursor(false);
				PC->SetInputMode(FInputModeGameOnly());
				FSlateApplication::Get().SetAllUserFocusToGameViewport();
			}

			ActiveWorm = NextWorm;
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: PossessNextWorm -> Team %d Worm '%s' possessed by '%s' | PhaseTag=%s"),
				NextWorm->TeamIndex,
				*NextWorm->GetName(),
				PC ? *PC->GetName() : TEXT("None"),
				*GetCurrentPhaseTag().ToString());
			OnWormPossessed.Broadcast(NextWorm);
		}

		++CurrentWormIndex;
	}
}

FGameplayTag AWormGameMode::GetCurrentPhaseTag() const
{
	return TurnStateMachine ? TurnStateMachine->GetCurrentPhaseTag() : FGameplayTag();
}

void AWormGameMode::RegisterActiveProjectile(AWormProjectileBase* Projectile)
{
	if (!Projectile)
	{
		return;
	}

	ActiveProjectiles.Add(Projectile);

	// Bind to detonation to clean up and reset camera
	Projectile->OnProjectileLanded.AddDynamic(this, &AWormGameMode::HandleProjectileLanded);
}

void AWormGameMode::FocusCameraOnProjectile()
{
	if (!CameraFollowProjectile || !GetWorld())
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		PC->SetViewTargetWithBlend(CameraFollowProjectile, 0.3f, EViewTargetBlendFunction::VTBlend_Cubic);
	}
}

UFUNCTION()
void AWormGameMode::HandleProjectileLanded(const FVector& LandLocation)
{
	// Remove from active list
	ActiveProjectiles.RemoveAllSwap([LandLocation](const TObjectPtr<AWormProjectileBase>& Proj)
	{
		return Proj && Proj->GetActorLocation() == LandLocation;
	});

	// Reset camera to active worm if no more projectiles
	if (ActiveProjectiles.IsEmpty() && ActiveWorm)
	{
		APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (PC)
		{
			PC->SetViewTargetWithBlend(ActiveWorm, 0.5f, EViewTargetBlendFunction::VTBlend_Cubic);
		}
	}
}

int32 AWormGameMode::GetAmmoCount(AWormCharacter* Worm) const
{
	if (!Worm || !AmmoByWorm.Contains(Worm))
	{
		return -1; // Unendlich, wenn keine Daten.
	}

	const TMap<FString, int32>& WeaponAmmoMap = AmmoByWorm[Worm];
	AWormWeaponToolBase* SelectedWeapon = Worm->GetSelectedWeapon();
	if (!SelectedWeapon)
	{
		return -1;
	}

	const FString WeaponPath = SelectedWeapon->GetPathName();
	const int32* AmmoPtr = WeaponAmmoMap.Find(WeaponPath);
	return AmmoPtr ? *AmmoPtr : -1;
}

bool AWormGameMode::ConsumeAmmo(AWormCharacter* Worm)
{
	if (!Worm)
	{
		return false;
	}

	int32 CurrentAmmo = GetAmmoCount(Worm);
	if (CurrentAmmo == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("WormGameMode: Wurf hat keine Munition mehr"));
		return false;
	}

	if (CurrentAmmo > 0)
	{
		FString WeaponPath = Worm->GetSelectedWeapon()->GetPathName();
		int32& AmmoRef = AmmoByWorm[Worm].FindOrAdd(WeaponPath, CurrentAmmo);
		AmmoRef--;
	}

	return true;
}

void AWormGameMode::ResetWeaponAmmo(AWormCharacter* Worm)
{
	if (!Worm)
	{
		return;
	}

	AmmoByWorm.Add(Worm);

	AWormWeaponToolBase* Weapon = Worm->GetSelectedWeapon();
	if (Weapon && Weapon->WeaponDefinition)
	{
		int32 InitialAmmo = Weapon->WeaponDefinition->AmmoCount;
		if (InitialAmmo > 0)
		{
			FString WeaponPath = Weapon->GetPathName();
			AmmoByWorm[Worm].Add(WeaponPath, InitialAmmo);
			UE_LOG(LogTemp, Log, TEXT("WormGameMode: Ammo reset fuer %s: %d"), *WeaponPath, InitialAmmo);
		}
	}
}

void AWormGameMode::SkipActiveTurn()
{
	if (!bTurnActive || !ActiveWorm)
	{
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Aktiver Wurm überspringt Zug"));
	bTurnActive = false;
	AdvanceToResolve();
	AdvanceToTurnEnd();
	PossessNextWorm();
	StartTurnCycle();
}

void AWormGameMode::SpawnCrateForCurrentTurn()
{
	if (!GetWorld())
	{
		return;
	}

	// Fallback: ersten registrierten Wurm verwenden, wenn kein ActiveWorm gesetzt.
	AWormCharacter* TargetWorm = ActiveWorm;
	if (!TargetWorm)
	{
		for (int32 TeamIdx = 0; TeamIdx < MaxTeamCount && !TargetWorm; ++TeamIdx)
		{
			const TArray<TObjectPtr<AWormCharacter>>& Queue = GetTeamQueueByIndex(TeamIdx);
			if (Queue.Num() > 0)
			{
				TargetWorm = Queue[0].Get();
			}
		}
	}
	if (!TargetWorm)
	{
		return;
	}

	const FVector WormLocation = TargetWorm->GetActorLocation();
	const FVector SpawnLocation(WormLocation.X + FMath::FRandRange(-300.0f, 300.0f), WormLocation.Y + FMath::FRandRange(-300.0f, 300.0f), WormLocation.Z + 800.0f);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWormCratePickup* Crate = GetWorld()->SpawnActor<AWormCratePickup>(AWormCratePickup::StaticClass(), SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	if (Crate)
	{
		ActiveCrates.Add(Crate);

		// Default-Reward: Health (Weapon-DA-Load als Placeholder).
		Crate->SetRewardHealth(50.0f);

		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Airdrop-Crate bei (%.0f, %.0f, %.0f) gespawnt"),
			SpawnLocation.X, SpawnLocation.Y, SpawnLocation.Z);
	}
}

void AWormGameMode::SpawnWaterPlane()
{
	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Placeholder: AActor mit StaticMesh (Plane) bei CurrentWaterZ.
	AActor* WaterActor = GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FVector(0.0f, 0.0f, CurrentWaterZ), FRotator::ZeroRotator, SpawnParams);
	if (WaterActor)
	{
		UStaticMeshComponent* PlaneMesh = NewObject<UStaticMeshComponent>(WaterActor);
		PlaneMesh->RegisterComponent();
		PlaneMesh->AttachToComponent(WaterActor->GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		UStaticMesh* PlaneMeshAsset = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")));
		if (PlaneMeshAsset)
		{
			PlaneMesh->SetStaticMesh(PlaneMeshAsset);
			PlaneMesh->SetRelativeScale3D(FVector(50.0f, 50.0f, 1.0f));
		}
		WaterPlaneActor = WaterActor;
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Wasser-Plane bei Z=%.0f gespawnt"), CurrentWaterZ);
	}
}

void AWormGameMode::SpawnCombatFeedback(const FVector& ImpactPoint, float Intensity)
{
	if (!GetWorld())
	{
		return;
	}

	// Lazy-Init: CombatFeedback-Actor spawnen (einmalig).
	if (!CombatFeedbackActor)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CombatFeedbackActor = GetWorld()->SpawnActor<AWormCombatFeedback>(AWormCombatFeedback::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	}

	if (CombatFeedbackActor)
	{
		CombatFeedbackActor->SpawnExplosionEffects(ImpactPoint, Intensity);
	}
}

void AWormGameMode::SpawnDamageNumberAtLocation(const FVector& WorldLocation, float DamageAmount)
{
	if (CombatFeedbackActor)
	{
		CombatFeedbackActor->SpawnDamageNumber(WorldLocation, DamageAmount);
	}
}

bool AWormGameMode::IsWormOnCooldown(AWormCharacter* Worm) const
{
	if (!Worm || !GetWorld())
	{
		return false;
	}
	const float* EndTime = WeaponCooldownByWorm.Find(Worm);
	return EndTime && *EndTime > GetWorld()->TimeSeconds;
}

// --- P5.1A: Server-Authoritative Replication ---

void AWormGameMode::SyncGameStateTurnState()
{
	if (!WormGameState || !HasAuthority())
	{
		return;
	}
	WormGameState->UpdateTurnState(CurrentTeamIndex, CurrentWormIndex, TurnTimeRemaining, GetCurrentPhaseTag());
}

void AWormGameMode::SyncGameStateWind()
{
	if (!WormGameState || !HasAuthority())
	{
		return;
	}
	WormGameState->SetServerWind(WindVelocity);
}

void AWormGameMode::SyncGameStateTeamCounts()
{
	if (!WormGameState || !HasAuthority())
	{
		return;
	}
	TArray<int32> Counts;
	Counts.SetNum(MaxTeamCount);
	for (int32 i = 0; i < MaxTeamCount; ++i)
	{
		Counts[i] = GetTeamQueueByIndex(i).Num();
	}
	WormGameState->UpdateTeamCounts(Counts);
}

void AWormGameMode::SyncGameStateMatchResult(int32 WinningTeamIndex)
{
	if (!WormGameState || !HasAuthority())
	{
		return;
	}
	WormGameState->SetMatchResult(WinningTeamIndex);
}

AWormPlayerState* AWormGameMode::GetWormPlayerState(AController* C) const
{
	if (!C)
	{
		return nullptr;
	}
	return Cast<AWormPlayerState>(C->PlayerState);
}

void AWormGameMode::SyncVoxelWorldState()
{
	if (!WormGameState || !HasAuthority() || !VoxelWorldActor)
	{
		return;
	}

	// Sync Insel-Seed (für deterministische Terrain-Rekonstruktion auf Clients).
	WormGameState->SyncIslandSeed(VoxelWorldActor->IslandSeed);

	// Sync kompletten Krater-Log (Late-Join: Komplette History, Delta: nur neue Krater).
	WormGameState->SyncCraterLog(VoxelWorldActor->CraterCenters, VoxelWorldActor->CraterRadii, VoxelWorldActor->CraterFalloffSharpness);
}

// --- P5.1G: Spectator-Modus & Join-in-Progress ---

void AWormGameMode::MarkPlayerAsSpectator(APlayerController* PC)
{
	if (!PC || !HasAuthority())
	{
		return;
	}

	// Markiere als Spectator in PlayerState.
	AWormPlayerState* PS = GetWormPlayerState(PC);
	if (PS)
	{
		PS->SetIsSpectator(true);
	}

	// Update Spectator-Count.
	if (WormGameState)
	{
		WormGameState->UpdateSpectatorCount(WormGameState->SpectatorCount + 1);
	}
}

bool AWormGameMode::AllowSpectatorRejoin(APlayerController* PC)
{
	if (!PC || !HasAuthority())
	{
		return false;
	}

	AWormPlayerState* PS = GetWormPlayerState(PC);
	if (!PS || !PS->GetIsSpectator())
	{
		return false;
	}

	// Re-Join nur wenn Team noch Würmer hat.
	int32 TeamIndex = PS->GetTeamIndex();
	if (TeamIndex < 0 || TeamIndex >= MaxTeamCount)
	{
		return false;
	}

	// Prüfe ob Team noch Würmer in Queue hat.
	const TArray<TObjectPtr<AWormCharacter>>& TeamQueue = GetTeamQueueByIndex(TeamIndex);
	if (TeamQueue.Num() == 0)
	{
		return false;
	}

	// Re-Join erlauben: Spectator-Status entfernen.
	PS->SetIsSpectator(false);
	if (WormGameState)
	{
		WormGameState->UpdateSpectatorCount(FMath::Max(0, WormGameState->SpectatorCount - 1));
	}

	return true;
}

void AWormGameMode::ChangeSpectatorMode(APlayerController* PC, int32 ModeInt)
{
	if (!PC || !HasAuthority())
	{
		return;
	}

	// Validiere Mode (0=FreeFly, 1=FollowWorm, 2=FollowProjectile).
	if (ModeInt < 0 || ModeInt > 2)
	{
		return;
	}

	// Update in GameState (repliziert an Clients).
	if (WormGameState)
	{
		WormGameState->UpdateSpectatorMode(PC->PlayerState ? PC->PlayerState->GetPlayerId() : -1, ModeInt);
	}
}

// --- Section D: Action-Replay / Killcam ---

void AWormGameMode::RecordKill(AWormCharacter* Killer, AWormCharacter* Victim)
{
	if (!Killer || !Victim)
	{
		return;
	}

	// Determine killer's PlayerStateId.
	int32 KillerPSId = -1;
	if (Killer->Controller)
	{
		AWormPlayerState* KillerPS = GetWormPlayerState(Killer->Controller);
		if (KillerPS)
		{
			KillerPSId = KillerPS->GetPlayerId();
		}
	}

	// Record timestamp for multi-kill window tracking.
	const float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	TArray<float>& Timestamps = RecentKillTimestamps.FindOrAdd(KillerPSId);
	Timestamps.Add(CurrentTime);

	// Prune timestamps outside the window.
	Timestamps.RemoveAll([CurrentTime, this](float TS)
	{
		return (CurrentTime - TS) > MultiKillWindowSeconds;
	});
}

int32 AWormGameMode::GetRecentKillCount(int32 PlayerStateId) const
{
	const TArray<float>* Timestamps = RecentKillTimestamps.Find(PlayerStateId);
	if (!Timestamps)
	{
		return 0;
	}

	const float CurrentTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	int32 Count = 0;
	for (float TS : *Timestamps)
	{
		if ((CurrentTime - TS) <= MultiKillWindowSeconds)
		{
			++Count;
		}
	}
	return Count;
}

void AWormGameMode::CheckKillcamTrigger(AWormCharacter* Killer, AWormCharacter* Victim, bool bIsEnvironmental)
{
	if (!WormGameState || !HasAuthority())
	{
		return;
	}

	// Determine victim's PlayerStateId.
	int32 VictimPSId = -1;
	if (Victim && Victim->Controller)
	{
		AWormPlayerState* VictimPS = GetWormPlayerState(Victim->Controller);
		if (VictimPS)
		{
			VictimPSId = VictimPS->GetPlayerId();
		}
	}

	FWormKillcamTriggerEvent Event;
	Event.KillLocation = Victim ? Victim->GetActorLocation() : FVector::ZeroVector;
	Event.VictimPlayerStateId = VictimPSId;

	bool bShouldTrigger = false;

	// Check for environmental kill (fall/water — no direct killer).
	if (bIsEnvironmental || !Killer)
	{
		Event.TriggerType = EWormKillcamTriggerType::Environmental;
		Event.KillerPlayerStateId = -1;
		bShouldTrigger = true;
	}
	// Check for multi-kill.
	else
	{
		int32 KillerPSId = -1;
		int32 KillerTeam = -1;
		if (Killer->Controller)
		{
			AWormPlayerState* KillerPS = GetWormPlayerState(Killer->Controller);
			if (KillerPS)
			{
				KillerPSId = KillerPS->GetPlayerId();
				KillerTeam = KillerPS->TeamIndex;
			}
		}

		Event.KillerPlayerStateId = KillerPSId;
		Event.KillerTeamIndex = KillerTeam;

		const int32 RecentKills = GetRecentKillCount(KillerPSId);
		if (RecentKills >= MultiKillThreshold)
		{
			Event.TriggerType = EWormKillcamTriggerType::MultiKill;
			Event.MultiKillCount = RecentKills;
			bShouldTrigger = true;
		}
		// Check for final blow (match-ending kill).
		else if (AreAllWormsEliminated())
		{
			Event.TriggerType = EWormKillcamTriggerType::FinalBlow;
			Event.bIsFinalKill = true;
			bShouldTrigger = true;
		}
	}

	if (bShouldTrigger)
	{
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Killcam trigger Type=%d KillerPS=%d VictimPS=%d"),
			static_cast<int32>(Event.TriggerType), Event.KillerPlayerStateId, Event.VictimPlayerStateId);
		WormGameState->TriggerKillcam(Event);
	}
}

// --- Section E: Disconnect- & Crash-Recovery ---

void AWormGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	if (!Exiting || !HasAuthority())
	{
		return;
	}

	HandlePlayerDisconnect(Exiting);
}

void AWormGameMode::HandlePlayerDisconnect(AController* LeavingPlayer)
{
	if (!LeavingPlayer)
	{
		return;
	}

	// Determine which worm the disconnecting player was possessing.
	AWormCharacter* PossessedWorm = LeavingPlayer->GetPawn<AWormCharacter>();
	const bool bWasActiveWorm = (PossessedWorm && ActiveWorm.Get() == PossessedWorm);

	// Determine the team index of the disconnecting player.
	int32 TeamIndex = -1;
	AWormPlayerState* PS = GetWormPlayerState(LeavingPlayer);
	if (PS)
	{
		TeamIndex = PS->TeamIndex;
	}

	UE_LOG(LogTemp, Log, TEXT("WormGameMode: Player disconnected (Team=%d, ActiveWorm=%s)"),
		TeamIndex, bWasActiveWorm ? TEXT("yes") : TEXT("no"));

	// If the disconnecting player's worm was the active worm, handle it.
	if (bWasActiveWorm && PossessedWorm)
	{
		if (bAIOntakeOnDisconnect && TeamIndex >= 0)
		{
			// Try to assign an AI controller to take over the worm.
			if (AssignAIControllerToWorm(PossessedWorm, TeamIndex))
			{
				UE_LOG(LogTemp, Log, TEXT("WormGameMode: AI controller assigned to disconnected player's worm"));
				return;
			}
		}

		// Fallback: remove the worm from the queue and advance to next.
		RemoveWormFromQueue(PossessedWorm);
		UE_LOG(LogTemp, Log, TEXT("WormGameMode: Disconnecting player's worm removed from queue"));
	}

	// If it was the active worm's turn, we need to advance or abort.
	if (bTurnActive && bWasActiveWorm)
	{
		// If AI took over, let the AI continue its turn (no abort).
		// If worm was removed, abort the turn.
		if (!bAIOntakeOnDisconnect || TeamIndex < 0)
		{
			AbortActiveTurn();
		}
	}
}

bool AWormGameMode::AssignAIControllerToWorm(AWormCharacter* Worm, int32 TeamIndex)
{
	if (!Worm || TeamIndex < 0)
	{
		return false;
	}

	// Spawn an AI controller and possess the worm.
	UClass* AIClass = AWormAIController::StaticClass();
	if (!AIClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("WormGameMode: AWormAIController class not available for AI takeover"));
		return false;
	}

	AController* AIController = GetWorld()->SpawnActor<AController>(AIClass);
	if (!AIController)
	{
		UE_LOG(LogTemp, Warning, TEXT("WormGameMode: Failed to spawn AI controller for disconnect takeover"));
		return false;
	}

	AIController->Possess(Worm);
	UE_LOG(LogTemp, Log, TEXT("WormGameMode: AI controller possessing worm for Team %d after disconnect"), TeamIndex);
	return true;
}