#include "MapEditor/WormMapEditorMode.h"
#include "UI/WormMapEditorWidget.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

WormsIsland::FWormIslandParams FWormMapGeneratorSettings::ToIslandParams() const
{
	WormsIsland::FWormIslandParams Params;
	const float Scale = FMath::Clamp(IslandScale, 0.5f, 2.5f);
	Params.Seed = Seed;
	Params.IslandRadius = 1200.0f * Scale;
	Params.PeakHeight = 380.0f * Scale;
	Params.NoiseAmplitude = 110.0f * Scale;
	Params.CavernDensity = FMath::Clamp(CavernDensity, 0.0f, 1.0f);
	Params.BridgeCount = FMath::Max(0, BridgeCount);
	Params.bMirrorSymmetry = bMirrorSymmetry;

	switch (Biome)
	{
	case EWormMapBiome::ClassicAtoll:
		Params.IslandType = 0;
		Params.IslandCount = 1;
		Params.PalmDensity = 0.1f;
		break;
	case EWormMapBiome::SunbleachedAtoll:
		Params.IslandType = 0;
		Params.IslandCount = FMath::Max(2, BridgeCount > 0 ? 2 : 1);
		Params.IslandSpacing = 1800.0f * Scale;
		Params.PalmDensity = 0.3f;
		break;
	case EWormMapBiome::IroncladFoundry:
		Params.IslandType = 1;
		Params.IslandCount = 1;
		Params.FortressFloors = 3;
		Params.SteelBeamDensity = 0.35f;
		Params.ShaftWidth = 2;
		Params.ExplosiveBarrelsPerFloor = 4;
		break;
	case EWormMapBiome::ObsidianCaldera:
		Params.IslandType = 2;
		Params.IslandCount = 1;
		Params.LavaHeight = -250.0f;
		Params.ObsidianArchDensity = 0.3f;
		break;
	}

	return Params;
}

AWormMapEditorMode::AWormMapEditorMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr;
	EditorWidgetClass = UWormMapEditorWidget::StaticClass();
}

void AWormMapEditorMode::StartPlay()
{
	Super::StartPlay();

	InitializeEditorWorld();

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			TSubclassOf<UWormMapEditorWidget> WidgetCls = EditorWidgetClass ? EditorWidgetClass : TSubclassOf<UWormMapEditorWidget>(UWormMapEditorWidget::StaticClass());
			EditorWidget = CreateWidget<UWormMapEditorWidget>(PC, WidgetCls);
			if (EditorWidget)
			{
				EditorWidget->BindToEditorMode(this);
				EditorWidget->AddToViewport(10);
			}
			PC->bShowMouseCursor = true;
			PC->SetInputMode(FInputModeGameAndUI());
		}
	}
}

void AWormMapEditorMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdatePreviewCamera(DeltaSeconds);
}

void AWormMapEditorMode::InitializeEditorWorld()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!PreviewVoxelWorld)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Name = MakeUniqueObjectName(World, AWormVoxelWorld::StaticClass(), TEXT("PreviewVoxelWorld"));
		PreviewVoxelWorld = World->SpawnActor<AWormVoxelWorld>(AWormVoxelWorld::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (PreviewVoxelWorld)
		{
			PreviewVoxelWorld->ChunkGridDimensions = EditorChunkGridDimensions;
		}
	}

	if (!EditableVoxelWorld)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Name = MakeUniqueObjectName(World, AWormVoxelWorld::StaticClass(), TEXT("EditableVoxelWorld"));
		EditableVoxelWorld = World->SpawnActor<AWormVoxelWorld>(AWormVoxelWorld::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		if (EditableVoxelWorld)
		{
			EditableVoxelWorld->ChunkGridDimensions = EditorChunkGridDimensions;
			EditableVoxelWorld->SetActorHiddenInGame(true);
			EditableVoxelWorld->SetActorEnableCollision(false);
		}
	}

	if (!PreviewCameraActor)
	{
		FActorSpawnParameters CamParams;
		CamParams.Name = MakeUniqueObjectName(World, ACameraActor::StaticClass(), TEXT("MapEditorPreviewCamera"));
		PreviewCameraActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector(-PreviewOrbitRadius, 0.0f, PreviewCameraHeight), FRotator(-20.0f, 0.0f, 0.0f), CamParams);
		if (PreviewCameraActor)
		{
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				PC->SetViewTarget(PreviewCameraActor);
			}
		}
	}

	RegeneratePreview();
}

int32 AWormMapEditorMode::RandomizeMap()
{
	const int32 OldSeed = GeneratorSettings.Seed;
	int32 NewSeed = FMath::Rand();
	if (NewSeed == OldSeed)
	{
		NewSeed = OldSeed + 1;
	}
	GeneratorSettings.Seed = NewSeed;
	RegeneratePreview();
	return GeneratorSettings.Seed;
}

void AWormMapEditorMode::SetGeneratorSettings(const FWormMapGeneratorSettings& NewSettings)
{
	GeneratorSettings = NewSettings;
	RegeneratePreview();
}

void AWormMapEditorMode::RegeneratePreview()
{
	if (!PreviewVoxelWorld)
	{
		return;
	}

	bPreviewBaked = false;
	PreviewVoxelWorld->ChunkGridDimensions = EditorChunkGridDimensions;
	PreviewVoxelWorld->SetActorHiddenInGame(false);
	PreviewVoxelWorld->SetActorEnableCollision(true);

	if (EditableVoxelWorld)
	{
		EditableVoxelWorld->SetActorHiddenInGame(true);
		EditableVoxelWorld->SetActorEnableCollision(false);
	}

	const WormsIsland::FWormIslandParams Params = GeneratorSettings.ToIslandParams();

	PreviewVoxelWorld->InitializeWorld([&Params](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& Chunk)
	{
		const TFunctionRef<int32(const FVector&)> MaterialFunc =
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandMaterialId(WorldPos, Params);
			};

		Chunk.InitializeFromDensityFunction(
			[&Params](const FVector& WorldPos)
			{
				return WormsIsland::EvalIslandDensity(WorldPos, Params);
			},
			&MaterialFunc);
	});

	BuildSpawnAndBarrelPreviews(Params);

	PreviewOrbitRadius = FMath::Max(1200.0f, Params.IslandRadius * 1.65f);
	PreviewCameraHeight = FMath::Max(500.0f, Params.PeakHeight * 2.1f);
	UpdatePreviewCamera(0.0f);

	if (EditorWidget)
	{
		EditorWidget->RefreshFromEditorMode();
	}
}

bool AWormMapEditorMode::BakePreviewToEditableWorld()
{
	if (!PreviewVoxelWorld || !EditableVoxelWorld)
	{
		return false;
	}

	EditableVoxelWorld->ChunkGridDimensions = PreviewVoxelWorld->ChunkGridDimensions;
	EditableVoxelWorld->InitializeWorld([this](const FIntVector& ChunkIdx, UWormVoxelChunkComponent& DestChunk)
	{
		if (const UWormVoxelChunkComponent* SrcChunk = PreviewVoxelWorld->GetChunkAtIndex(ChunkIdx))
		{
			DestChunk.CopyVoxelFieldsFrom(*SrcChunk);
		}
	});

	PreviewVoxelWorld->SetActorHiddenInGame(true);
	PreviewVoxelWorld->SetActorEnableCollision(false);

	EditableVoxelWorld->SetActorHiddenInGame(false);
	EditableVoxelWorld->SetActorEnableCollision(true);

	bPreviewBaked = true;

	if (EditorWidget)
	{
		EditorWidget->RefreshFromEditorMode();
	}
	return true;
}

bool AWormMapEditorMode::SculptAtWorldPos(const FVector& WorldPos, float Radius, bool bAddTerrain, int32 MaterialId)
{
	if (!bPreviewBaked || !EditableVoxelWorld)
	{
		return false;
	}

	if (bAddTerrain)
	{
		for (const TPair<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>& Pair : EditableVoxelWorld->GetChunkSpatialHash())
		{
			if (UWormVoxelChunkComponent* Chunk = Pair.Value.Get())
			{
				Chunk->ApplyAdditiveBrush(WorldPos, Radius, MaterialId);
			}
		}
	}
	else
	{
		TMap<int32, float> ResistanceLookup;
		for (int32 MatId = 1; MatId <= 9; ++MatId)
		{
			ResistanceLookup.Add(MatId, EditableVoxelWorld->GetMaterialBlastResistance(MatId));
		}
		EditableVoxelWorld->ApplySphericalCrater(WorldPos, Radius, 1.0f, ResistanceLookup);
	}

	return true;
}

bool AWormMapEditorMode::SculptWithBrush(const FVector& WorldPos, float Radius, EWormSculptBrushShape Shape,
	EWormSculptMode Mode, int32 MaterialId, bool bMirrorX)
{
	if (!bPreviewBaked || !EditableVoxelWorld)
	{
		return false;
	}

	const float ClampedRadius = FMath::Max(25.0f, Radius);

	// Symmetrie-Achse: gespiegelte Position (X-Achse um 0).
	TArray<FVector> Targets;
	Targets.Add(WorldPos);
	if (bMirrorX)
	{
		Targets.Add(FVector(-WorldPos.X, WorldPos.Y, WorldPos.Z));
	}

	for (const FVector& Target : Targets)
	{
		for (const TPair<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>& Pair : EditableVoxelWorld->GetChunkSpatialHash())
		{
			UWormVoxelChunkComponent* Chunk = Pair.Value.Get();
			if (!Chunk)
			{
				continue;
			}

			switch (Mode)
			{
			case EWormSculptMode::Add:
				switch (Shape)
				{
				case EWormSculptBrushShape::Sphere:
					Chunk->ApplyAdditiveBrush(Target, ClampedRadius, MaterialId);
					break;
				case EWormSculptBrushShape::Box:
					Chunk->ApplyBrushBox(Target, ClampedRadius, true, MaterialId);
					break;
				case EWormSculptBrushShape::Cylinder:
					Chunk->ApplyBrushCylinder(Target, ClampedRadius, ClampedRadius, true, MaterialId);
					break;
				}
				break;

			case EWormSculptMode::Subtract:
				switch (Shape)
				{
				case EWormSculptBrushShape::Sphere:
				{
					TMap<int32, float> ResistanceLookup;
					for (int32 MatId = 1; MatId <= 9; ++MatId)
					{
						ResistanceLookup.Add(MatId, EditableVoxelWorld->GetMaterialBlastResistance(MatId));
					}
					EditableVoxelWorld->ApplySphericalCrater(Target, ClampedRadius, 1.0f, ResistanceLookup);
					break;
				}
				case EWormSculptBrushShape::Box:
					Chunk->ApplyBrushBox(Target, ClampedRadius, false, MaterialId);
					break;
				case EWormSculptBrushShape::Cylinder:
					Chunk->ApplyBrushCylinder(Target, ClampedRadius, ClampedRadius, false, MaterialId);
					break;
				}
				break;

			case EWormSculptMode::Smooth:
				Chunk->ApplySmoothBrush(Target, ClampedRadius);
				break;
			}
		}
	}

	return true;
}

bool AWormMapEditorMode::PlaceObjectMarker(const FVector& Location, bool bIsBarrel, int32 TeamIndex)
{
	FWormMapSpawnPreview Marker;
	Marker.Location = Location;
	Marker.bIsBarrel = bIsBarrel;
	Marker.TeamIndex = bIsBarrel ? -1 : TeamIndex;
	PlacedObjectMarkers.Add(Marker);
	return true;
}

bool AWormMapEditorMode::RemoveObjectMarker(const FVector& Location, float Tolerance)
{
	int32 BestIdx = INDEX_NONE;
	float BestDistSq = FMath::Square(Tolerance);

	for (int32 i = 0; i < PlacedObjectMarkers.Num(); ++i)
	{
		const float DistSq = FVector::DistSquared(PlacedObjectMarkers[i].Location, Location);
		if (DistSq < BestDistSq)
		{
			BestDistSq = DistSq;
			BestIdx = i;
		}
	}

	if (BestIdx != INDEX_NONE)
	{
		PlacedObjectMarkers.RemoveAt(BestIdx);
		return true;
	}
	return false;
}

bool AWormMapEditorMode::SerializeMapJson(const FString& MapName, FString& OutJson) const
{
	TSharedRef<FJsonObject> RootObj = MakeShared<FJsonObject>();
	RootObj->SetStringField(TEXT("mapName"), MapName);
	RootObj->SetNumberField(TEXT("seed"), GeneratorSettings.Seed);
	RootObj->SetNumberField(TEXT("biome"), static_cast<int32>(GeneratorSettings.Biome));
	RootObj->SetNumberField(TEXT("islandScale"), GeneratorSettings.IslandScale);
	RootObj->SetNumberField(TEXT("cavernDensity"), GeneratorSettings.CavernDensity);
	RootObj->SetNumberField(TEXT("bridgeCount"), GeneratorSettings.BridgeCount);
	RootObj->SetBoolField(TEXT("mirrorSymmetry"), GeneratorSettings.bMirrorSymmetry);
	RootObj->SetBoolField(TEXT("baked"), bPreviewBaked);

	const AWormVoxelWorld* SourceWorld = (bPreviewBaked && EditableVoxelWorld) ? EditableVoxelWorld.Get() : PreviewVoxelWorld.Get();
	if (SourceWorld)
	{
		RootObj->SetNumberField(TEXT("chunkCount"), SourceWorld->GetChunkSpatialHash().Num());
	}

	TArray<TSharedPtr<FJsonValue>> MarkerArray;
	for (const FWormMapSpawnPreview& Marker : PreviewMarkers)
	{
		TSharedRef<FJsonObject> MObj = MakeShared<FJsonObject>();
		MObj->SetNumberField(TEXT("x"), Marker.Location.X);
		MObj->SetNumberField(TEXT("y"), Marker.Location.Y);
		MObj->SetNumberField(TEXT("z"), Marker.Location.Z);
		MObj->SetBoolField(TEXT("isBarrel"), Marker.bIsBarrel);
		MObj->SetNumberField(TEXT("teamIndex"), Marker.TeamIndex);
		MarkerArray.Add(MakeShared<FJsonValueObject>(MObj));
	}
	RootObj->SetArrayField(TEXT("markers"), MarkerArray);

	// P4.1: Manuell platzierte Objekt-Marker in .wmap persistieren.
	TArray<TSharedPtr<FJsonValue>> PlacedMarkerArray;
	for (const FWormMapSpawnPreview& Marker : PlacedObjectMarkers)
	{
		TSharedRef<FJsonObject> MObj = MakeShared<FJsonObject>();
		MObj->SetNumberField(TEXT("x"), Marker.Location.X);
		MObj->SetNumberField(TEXT("y"), Marker.Location.Y);
		MObj->SetNumberField(TEXT("z"), Marker.Location.Z);
		MObj->SetBoolField(TEXT("isBarrel"), Marker.bIsBarrel);
		MObj->SetNumberField(TEXT("teamIndex"), Marker.TeamIndex);
		PlacedMarkerArray.Add(MakeShared<FJsonValueObject>(MObj));
	}
	RootObj->SetArrayField(TEXT("placedObjects"), PlacedMarkerArray);

	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutJson);
	return FJsonSerializer::Serialize(RootObj, Writer);
}

bool AWormMapEditorMode::SaveCustomMap(const FString& MapName, FString& OutFilePath) const
{
	const FString CleanName = MapName.IsEmpty() ? TEXT("CustomWormMap") : MapName;
	const FString Dir = FPaths::ProjectSavedDir() / TEXT("CustomMaps");
	IFileManager::Get().MakeDirectory(*Dir, true);
	OutFilePath = Dir / (CleanName + TEXT(".wmap"));

	FString JsonStr;
	if (!SerializeMapJson(CleanName, JsonStr))
	{
		return false;
	}
	return FFileHelper::SaveStringToFile(JsonStr, *OutFilePath);
}

bool AWormMapEditorMode::ExportToMod(const FString& MapName, FString& OutModDir) const
{
	const FString CleanName = MapName.IsEmpty() ? TEXT("CustomWormMap") : MapName;
	OutModDir = FPaths::ProjectDir() / TEXT("Mods") / CleanName;
	IFileManager::Get().MakeDirectory(*OutModDir, true);

	FString WmapJson;
	if (!SerializeMapJson(CleanName, WmapJson))
	{
		return false;
	}
	const FString WmapPath = OutModDir / (CleanName + TEXT(".wmap"));
	if (!FFileHelper::SaveStringToFile(WmapJson, *WmapPath))
	{
		return false;
	}

	TSharedRef<FJsonObject> ModObj = MakeShared<FJsonObject>();
	ModObj->SetStringField(TEXT("id"), CleanName);
	ModObj->SetStringField(TEXT("name"), CleanName);
	ModObj->SetStringField(TEXT("version"), TEXT("1.0.0"));
	ModObj->SetStringField(TEXT("mapFile"), CleanName + TEXT(".wmap"));

	FString ModJson;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&ModJson);
	if (!FJsonSerializer::Serialize(ModObj, Writer))
	{
		return false;
	}

	return FFileHelper::SaveStringToFile(ModJson, *(OutModDir / TEXT("mod.json")));
}

void AWormMapEditorMode::UpdatePreviewCamera(float DeltaSeconds)
{
	if (!PreviewCameraActor)
	{
		return;
	}

	PreviewOrbitAngle += DeltaSeconds * 12.0f;
	const float Rad = FMath::DegreesToRadians(PreviewOrbitAngle);
	const FVector CamPos(
		FMath::Cos(Rad) * PreviewOrbitRadius,
		FMath::Sin(Rad) * PreviewOrbitRadius,
		PreviewCameraHeight);

	const FRotator LookRot = (FVector(0.0f, 0.0f, 100.0f) - CamPos).Rotation();
	PreviewCameraActor->SetActorLocationAndRotation(CamPos, LookRot);
}

void AWormMapEditorMode::BuildSpawnAndBarrelPreviews(const WormsIsland::FWormIslandParams& Params)
{
	PreviewMarkers.Reset();
	if (!GeneratorSettings.bPreviewSpawnsAndBarrels)
	{
		return;
	}

	FRandomStream Stream(Params.Seed + 77);
	const float SampleRadius = FMath::Max(200.0f, Params.IslandRadius * 0.55f);

	// 4 Team-Spawns (symmetrisch falls bMirrorSymmetry aktiv).
	for (int32 TeamIdx = 0; TeamIdx < 4; ++TeamIdx)
	{
		float X = 0.0f;
		float Y = 0.0f;
		if (Params.bMirrorSymmetry)
		{
			const float Sign = (TeamIdx % 2 == 0) ? 1.0f : -1.0f;
			X = Sign * (150.0f + (TeamIdx / 2) * 250.0f);
			Y = (TeamIdx / 2 == 0) ? 120.0f : -120.0f;
		}
		else
		{
			const float Angle = (TeamIdx * 90.0f) + Stream.FRandRange(-20.0f, 20.0f);
			const float Dist = Stream.FRandRange(SampleRadius * 0.3f, SampleRadius);
			X = FMath::Cos(FMath::DegreesToRadians(Angle)) * Dist;
			Y = FMath::Sin(FMath::DegreesToRadians(Angle)) * Dist;
		}

		const float Z = WormsIsland::EvalIslandSurfaceHeight(X, Y, Params) + 111.0f;
		FWormMapSpawnPreview SpawnMarker;
		SpawnMarker.Location = FVector(X, Y, Z);
		SpawnMarker.bIsBarrel = false;
		SpawnMarker.TeamIndex = TeamIdx;
		PreviewMarkers.Add(SpawnMarker);
	}

	// 4 Explosive Barrel Previews
	for (int32 BarrelIdx = 0; BarrelIdx < 4; ++BarrelIdx)
	{
		const float X = Stream.FRandRange(-SampleRadius, SampleRadius);
		const float Y = Stream.FRandRange(-SampleRadius, SampleRadius);
		const float Z = WormsIsland::EvalIslandSurfaceHeight(X, Y, Params) + 50.0f;

		FWormMapSpawnPreview BarrelMarker;
		BarrelMarker.Location = FVector(X, Y, Z);
		BarrelMarker.bIsBarrel = true;
		BarrelMarker.TeamIndex = -1;
		PreviewMarkers.Add(BarrelMarker);
	}
}
