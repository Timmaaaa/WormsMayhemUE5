Du bist ein Senior Unreal Engine 5.5+ C++ Gameplay- & Engine-Architekt.
Erstelle für mein Projekt "WormsMayhemUE5" (ein voll mod-barer 3D-Klon von Worms Ultimate Mayhem) die initialen C++-Build-Dateien, Header (.h) und Implementierungen (.cpp) exakt passend zur folgenden Projektstruktur.

=== PROJEKTSTRUKTUR ===
- WormsMayhem.uproject (Engine 5.5, Modules: WormsMayhem, WormsCore; Plugins: GeometryScripting, StructUtils, WormsBaseGame, WormsModSDK)
- Source/WormsMayhem.Target.cs & Source/WormsMayhemEditor.Target.cs
- Source/WormsMayhem/ (WormsMayhem.Build.cs, WormsMayhem.h, WormsMayhem.cpp)
- Source/WormsCore/ (WormsCore.Build.cs, Public/WormsCore.h, Private/WormsCore.cpp)
  - Public/Voxel/ & Private/Voxel/
  - Public/Turn/ & Private/Turn/
  - Public/Movement/ & Private/Movement/
  - Public/Weapons/ & Private/Weapons/
- Plugins/WormsModSDK/Source/WormsModSDK/ (WormsModSDK.Build.cs, Public/, Private/)

=== ZU ERSTELLENDE KLASSEN & DATEIEN ===
1. Build- & Modul-Setup:
   - WormsMayhem.Target.cs, WormsMayhemEditor.Target.cs (DefaultBuildSettings = BuildSettingsVersion.V5; IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;)
   - WormsCore.Build.cs mit Abhängigkeiten: Core, CoreUObject, Engine, InputCore, GameplayTags, GeometryCore, GeometryFramework, DynamicMesh, StructUtils
   - WormsModSDK.Build.cs mit Abhängigkeiten: Core, CoreUObject, Engine, WormsCore, PakFile, Json, JsonUtilities, AssetRegistry

2. Voxel-Terrain-System (Source/WormsCore/.../Voxel/):
   - UWormVoxelMaterialAsset (UPrimaryDataAsset: MaterialId, BlastResistance, Restitution, bAllowRopeAttach, SurfaceColor)
   - AWormVoxelWorld (AActor: Spatial-Hash TMap<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>, ChunkSize=16, VoxelSize=25.0f, ApplySphericalCrater, HasPendingChunkRebuilds)
   - UWormVoxelChunkComponent (UDynamicMeshComponent: 16x16x16 SDF DensityField & MaterialIds, MarkChunkDirty, TriggerAsyncRebuild)
   - FWormChunkMesherTask (FNonAbandonableTask: asynchrones Marching-Cubes/Surface-Nets Meshing auf Worker-Thread + AsyncTask(ENamedThreads::GameThread) Update inkl. Kollision)

3. Erweiterbare Runden-State-Machine (Source/WormsCore/.../Turn/):
   - IWormSimulationBlocker (UInterface mit BlueprintNativeEvent bool IsSimulationSettled() const)
   - UWormTurnStateBase (UObject, Blueprintable, Within=WormTurnStateMachine: FGameplayTag PhaseTag, OnEnterState, TickState, OnExitState)
   - UWormTurnStateMachine (UActorComponent: Zustandswechsel, Prüfen aller IWormSimulationBlocker für PostActionResolve, OnTurnPhaseChanged Delegate)
   - UWormSchemeAsset (UPrimaryDataAsset: TurnTimeSeconds, RetreatTimeSeconds, GravityScale, FallDamageMultiplier)
   - AWormGameMode (AGameModeBase: Team-/Wurm-Queue, Hot-Seat PossessNextWorm, WindVelocity, ActiveScheme)

4. Ninja-Seil & Movement (Source/WormsCore/.../Movement/):
   - AWormCharacter (ACharacter: Health, TeamIndex, Fallschaden-Tracking, EquipWeapon)
   - UWormMovementComponent (UCharacterMovementComponent: Custom Movement Modes CMOVE_NinjaRope, CMOVE_Jetpack, CMOVE_Parachute in PhysCustom)
   - UWormRopeComponent (UActorComponent: TArray<FVector> WrapPoints, FireRope, DetachRope, AdjustLength, analytisches Wrap/Unwrap per LineTraceSingleByChannel und Pendel-Constraint)

5. Ballistik & Modulare Waffen-Payloads (Source/WormsCore/.../Weapons/):
   - FWormPayloadEffect (USTRUCT Basis) + Sub-Structs FWormCraterPayload, FWormKnockbackPayload, FWormClusterPayload, FWormStatusPayload für FInstancedStruct
   - UWormWeaponDefinition (UPrimaryDataAsset: DisplayName, ProjectileClass, WindInfluence, TArray<FInstancedStruct> OnDetonatePayloads)
   - UWormBallisticsComponent (UActorComponent: deterministische 1/120s Substep-Simulation für Flug & 3D-Zielparabel unter Wind/Gravitation)
   - AWormWeaponToolBase & AWormProjectileBase (AActor, Blueprintable, implementieren IWormSimulationBlocker)

6. Community-Modding Subsystem (Plugins/WormsModSDK/Source/WormsModSDK/):
   - FWormModManifest (USTRUCT: ModId, DisplayName, Version, Author, LoadOrder)
   - UWormModManagerSubsystem (UGameInstanceSubsystem: scannt Mods/*/mod.json beim Start, lädt JSON-Schemes/Weapon-Overrides und mountet Community-.pak-Dateien via FPakPlatformFile + UAssetManager::ScanPathsForPrimaryAssets)

=== STRIKTE REGELN FÜR DIE AUSGABE ===
- Verwende ausschließlich gültige UE 5.5 C++ Header-Pfade (z. B. "Components/DynamicMeshComponent.h", "StructUtils/InstancedStruct.h", "IPlatformFilePak.h", "Engine/AssetManager.h").
- Gib jede Datei mit exaktem relativem Dateipfad als Überschrift (z. B. `### Source/WormsCore/WormsCore.Build.cs`) und vollständigem, kompilierbarem Codeblock aus (keine `// TODO` Platzhalter bei Kernlogik).
- Beginne direkt mit der ersten Datei ohne Einleitung.