#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "MapEditor/WormMapEditorMode.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

#if !UE_BUILD_SHIPPING

namespace
{
	UWorld* CreateEditorTestWorld(AWormMapEditorMode*& OutEditor)
	{
		OutEditor = nullptr;
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		if (!World)
		{
			return nullptr;
		}
		OutEditor = World->SpawnActor<AWormMapEditorMode>();
		if (!OutEditor)
		{
			World->DestroyWorld(false);
			return nullptr;
		}
		OutEditor->EditorChunkGridDimensions = FIntVector(2, 2, 2);
		OutEditor->InitializeEditorWorld();
		if (!OutEditor->BakePreviewToEditableWorld())
		{
			OutEditor->Destroy();
			World->DestroyWorld(false);
			return nullptr;
		}
		return World;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormMapEditorSculptingBrushesTest,
	"Worms.MapEditor.SculptingBrushes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormMapEditorSculptingBrushesTest::RunTest(const FString& Parameters)
{
	AWormMapEditorMode* Editor = nullptr;
	UWorld* World = CreateEditorTestWorld(Editor);
	if (!TestTrue(TEXT("Editor-Setup (Bake) erfolgreich"), Editor != nullptr))
	{
		if (World) World->DestroyWorld(false);
		return false;
	}

	AWormVoxelWorld* Editable = Editor->GetEditableVoxelWorld();
	UWormVoxelChunkComponent* CenterChunk = Editable->GetChunkAtIndex(FIntVector::ZeroValue);
	UWormVoxelChunkComponent* CornerChunk = Editable->GetChunkAtIndex(FIntVector(0, 0, 0));
	if (!TestTrue(TEXT("Center-Chunk vorhanden"), CenterChunk != nullptr))
	{
		Editor->Destroy();
		World->DestroyWorld(false);
		return false;
	}
	if (!TestTrue(TEXT("Corner-Chunk (0,0,0) vorhanden"), CornerChunk != nullptr))
	{
		Editor->Destroy();
		World->DestroyWorld(false);
		return false;
	}

	const FVector Center = CenterChunk->LocalVoxelToWorld(8, 8, 8);

	// --- Sphere Add/Subtract am Chunk-(8,8,8) ---
	const bool bSphereAdd = Editor->SculptWithBrush(Center, 150.0f, EWormSculptBrushShape::Sphere, EWormSculptMode::Add, 3);
	TestTrue(TEXT("Sphere Add erfolgreich"), bSphereAdd);
	float D = 0.0f; int32 M = 0;
	CenterChunk->GetVoxelDensity(8, 8, 8, D, M);
	TestTrue(TEXT("Sphere Add macht Voxel solide"), D < WormsVoxel::DensitySolidThreshold);
	TestEqual(TEXT("Sphere Add setzt MaterialId 3 (Rock)"), M, 3);

	const bool bSphereSub = Editor->SculptWithBrush(Center, 150.0f, EWormSculptBrushShape::Sphere, EWormSculptMode::Subtract, 3);
	TestTrue(TEXT("Sphere Subtract erfolgreich"), bSphereSub);
	CenterChunk->GetVoxelDensity(8, 8, 8, D, M);
	TestTrue(TEXT("Sphere Subtract macht Voxel wieder fest"), D >= WormsVoxel::DensitySolidThreshold);

	// --- Box Add: Dichte senken + Material setzen (Voxel muss nicht vorher solid sein) ---
	// Box Add senkt Dichte um 2.0 (clamped auf -1.0). Wir pruefen nur dass Dichte < Schwelle.
	// Nutze Center-Chunk (8,8,8) nach Sphere-Subtract (Dichte >= 0 → Add → -1.0 solid).
	const FVector BoxPos = CenterChunk->LocalVoxelToWorld(8, 8, 8);
	const bool bBoxAdd = Editor->SculptWithBrush(BoxPos, 80.0f, EWormSculptBrushShape::Box, EWormSculptMode::Add, 1);
	TestTrue(TEXT("Box Add erfolgreich"), bBoxAdd);
	int32 BX = 0, BY = 0, BZ = 0;
	if (CenterChunk->WorldToLocalVoxel(BoxPos, BX, BY, BZ))
	{
		float BD = 0.0f; int32 BM = 0;
		CenterChunk->GetVoxelDensity(BX, BY, BZ, BD, BM);
		// Nach Subtract (Dichte >= 0) → Box Add (-2.0) → Dichte <= -1.0 < 0 = solid.
		TestTrue(TEXT("Box Add macht Voxel solide"), BD < WormsVoxel::DensitySolidThreshold);
		// MaterialId bleibt 3 (Rock) von Sphere Add, weil MaterialId != 0.
		TestEqual(TEXT("Box Add laedt MaterialId erhalten (3=Rock)"), BM, 3);
	}
	else
	{
		AddError(TEXT("Box-Position nicht im Center-Chunk"));
	}

	// --- Cylinder Subtract (gleicher Bereich) ---
	const bool bCylSub = Editor->SculptWithBrush(BoxPos, 80.0f, EWormSculptBrushShape::Cylinder, EWormSculptMode::Subtract, 1);
	TestTrue(TEXT("Cylinder Subtract erfolgreich"), bCylSub);
	if (CenterChunk->WorldToLocalVoxel(BoxPos, BX, BY, BZ))
	{
		float BD = 0.0f; int32 BM2 = 0;
		CenterChunk->GetVoxelDensity(BX, BY, BZ, BD, BM2);
		TestTrue(TEXT("Cylinder Subtract macht Voxel wieder fest"), BD >= WormsVoxel::DensitySolidThreshold);
	}

	// --- Smooth: Dichte bleibt solide ---
	const bool bSmooth = Editor->SculptWithBrush(BoxPos, 150.0f, EWormSculptBrushShape::Sphere, EWormSculptMode::Smooth, 1);
	TestTrue(TEXT("Smooth erfolgreich"), bSmooth);
	if (CenterChunk->WorldToLocalVoxel(BoxPos, BX, BY, BZ))
	{
		float BD = 0.0f; int32 BM3 = 0;
		CenterChunk->GetVoxelDensity(BX, BY, BZ, BD, BM3);
		TestTrue(TEXT("Smooth laedt Solid-State erhalten"), BD >= WormsVoxel::DensitySolidThreshold - 0.5f);
	}

	// --- Mirror Symmetrie: +X gepusht → -X ebenfalls (Center-Chunk) ---
	const FVector MirrorPos = CenterChunk->LocalVoxelToWorld(12, 4, 8);
	const bool bMirror = Editor->SculptWithBrush(MirrorPos, 80.0f, EWormSculptBrushShape::Sphere, EWormSculptMode::Add, 2, true);
	TestTrue(TEXT("Mirror Sculpt erfolgreich"), bMirror);

	const FVector MirroredTarget(-MirrorPos.X, MirrorPos.Y, MirrorPos.Z);
	bool bMirroredSolid = false;
	for (const TPair<FIntVector, TObjectPtr<UWormVoxelChunkComponent>>& Pair : Editable->GetChunkSpatialHash())
	{
		UWormVoxelChunkComponent* Chunk = Pair.Value.Get();
		int32 LX = 0, LY = 0, LZ = 0;
		if (Chunk->WorldToLocalVoxel(MirroredTarget, LX, LY, LZ))
		{
			float MD = 0.0f; int32 MM = 0;
			Chunk->GetVoxelDensity(LX, LY, LZ, MD, MM);
			bMirroredSolid = (MD < WormsVoxel::DensitySolidThreshold);
			break;
		}
	}
	TestTrue(TEXT("bMirrorX spiegelt Sculpt auf -X"), bMirroredSolid);

	Editor->Destroy();
	World->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormMapEditorObjectPlacementTest,
	"Worms.MapEditor.ObjectPlacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormMapEditorObjectPlacementTest::RunTest(const FString& Parameters)
{
	AWormMapEditorMode* Editor = nullptr;
	UWorld* World = CreateEditorTestWorld(Editor);
	if (!TestTrue(TEXT("Editor-Setup (Bake) erfolgreich"), Editor != nullptr))
	{
		if (World) World->DestroyWorld(false);
		return false;
	}

	const int32 InitialCount = Editor->GetPlacedObjectMarkers().Num();

	// Platzierung: 2 Team-Spawns + 1 Barrel.
	TestTrue(TEXT("Spawn-Marker Team 0"), Editor->PlaceObjectMarker(FVector(100.0f, 200.0f, 50.0f), false, 0));
	TestTrue(TEXT("Spawn-Marker Team 1"), Editor->PlaceObjectMarker(FVector(-300.0f, 150.0f, 60.0f), false, 1));
	TestTrue(TEXT("Barrel-Marker"), Editor->PlaceObjectMarker(FVector(500.0f, -100.0f, 40.0f), true));

	TestEqual(TEXT("3 Marker nach Platzierung"), Editor->GetPlacedObjectMarkers().Num(), InitialCount + 3);

	// Barrel-Marker bekommt TeamIndex -1.
	const TArray<FWormMapSpawnPreview>& Markers = Editor->GetPlacedObjectMarkers();
	bool bFoundBarrel = false;
	for (const FWormMapSpawnPreview& Marker : Markers)
	{
		if (Marker.bIsBarrel)
		{
			bFoundBarrel = true;
			TestEqual(TEXT("Barrel-Marker TeamIndex = -1"), Marker.TeamIndex, -1);
		}
	}
	TestTrue(TEXT("Barrel-Marker gefunden"), bFoundBarrel);

	// Entfernen: Marker bei (100, 200, 50) mit Toleranz 150.
	const bool bRemoved = Editor->RemoveObjectMarker(FVector(100.0f, 200.0f, 50.0f), 150.0f);
	TestTrue(TEXT("RemoveObjectMarker entfernt Spawn 0"), bRemoved);
	TestEqual(TEXT("2 Marker nach Entfernen"), Editor->GetPlacedObjectMarkers().Num(), InitialCount + 2);

	// Entfernen außerhalb Toleranz schlägt fehl.
	TestFalse(TEXT("RemoveObjectMarker ohne Treffer in Toleranz"), Editor->RemoveObjectMarker(FVector(99999.0f, 99999.0f, 0.0f), 150.0f));

	// .wmap persistiert placedObjects.
	FString SavedPath;
	TestTrue(TEXT("SaveCustomMap nach Platzierung"), Editor->SaveCustomMap(TEXT("__TestObjectPlacement__"), SavedPath));

	FString JsonContent;
	TestTrue(TEXT(".wmap lesbar"), FFileHelper::LoadFileToString(JsonContent, *SavedPath));
	TestTrue(TEXT(".wmap enthaelt placedObjects"), JsonContent.Contains(TEXT("placedObjects")));
	TestTrue(TEXT(".wmap enthaelt Barrel-Marker"), JsonContent.Contains(TEXT("isBarrel")));

	// Cleanup.
	IFileManager::Get().Delete(*SavedPath);

	Editor->Destroy();
	World->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING