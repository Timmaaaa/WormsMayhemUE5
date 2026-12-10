#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "MapEditor/WormMapEditorMode.h"
#include "Voxel/WormVoxelWorld.h"
#include "Voxel/WormVoxelChunkComponent.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#if !UE_BUILD_SHIPPING

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormMapEditorRandomPreviewAndBakeTest,
	"Worms.MapEditor.RandomMapPreviewAndBake",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormMapEditorRandomPreviewAndBakeTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("TestWorld erzeugt"), TestWorld != nullptr))
	{
		return false;
	}

	AWormMapEditorMode* EditorMode = TestWorld->SpawnActor<AWormMapEditorMode>();
	if (!TestTrue(TEXT("AWormMapEditorMode gespawnt"), EditorMode != nullptr))
	{
		TestWorld->DestroyWorld(false);
		return false;
	}

	EditorMode->EditorChunkGridDimensions = FIntVector(2, 2, 2);
	EditorMode->InitializeEditorWorld();

	AWormVoxelWorld* PreviewWorld = EditorMode->GetPreviewVoxelWorld();
	AWormVoxelWorld* EditableWorld = EditorMode->GetEditableVoxelWorld();

	if (!TestTrue(TEXT("PreviewVoxelWorld vorhanden"), PreviewWorld != nullptr) ||
		!TestTrue(TEXT("EditableVoxelWorld vorhanden"), EditableWorld != nullptr))
	{
		EditorMode->Destroy();
		TestWorld->DestroyWorld(false);
		return false;
	}

	TestEqual(TEXT("Preview-Chunks erzeugt (2x2x2 = 8)"), PreviewWorld->GetChunkSpatialHash().Num(), 8);
	TestFalse(TEXT("Vor Bake ist bPreviewBaked == false"), EditorMode->IsPreviewBaked());
	TestEqual(TEXT("8 Preview-Marker (4 Team-Spawns + 4 Barrels)"), EditorMode->GetPreviewMarkers().Num(), 8);

	// 1. Seed-Randomisierung & Live-Preview-Regenerierung prüfen.
	const int32 SeedBefore = EditorMode->GetGeneratorSettings().Seed;
	const int32 SeedAfter = EditorMode->RandomizeMap();
	TestNotEqual(TEXT("RandomizeMap aendert Seed"), SeedAfter, SeedBefore);

	// 2. Generator-Settings (Biome, MirrorSymmetry, CavernDensity, IslandScale, BridgeCount) testen.
	FWormMapGeneratorSettings CustomSettings = EditorMode->GetGeneratorSettings();
	CustomSettings.Biome = EWormMapBiome::SunbleachedAtoll;
	CustomSettings.IslandScale = 0.8f;
	CustomSettings.CavernDensity = 0.35f;
	CustomSettings.BridgeCount = 2;
	CustomSettings.bMirrorSymmetry = true;
	EditorMode->SetGeneratorSettings(CustomSettings);

	const WormsIsland::FWormIslandParams MirrorParams = CustomSettings.ToIslandParams();
	const float LeftH = WormsIsland::EvalIslandSurfaceHeight(-200.0f, 50.0f, MirrorParams);
	const float RightH = WormsIsland::EvalIslandSurfaceHeight(200.0f, 50.0f, MirrorParams);
	TestEqual(TEXT("bMirrorSymmetry erzeugt identische Hoehe bei +X/-X"), LeftH, RightH);

	// 3. Bake Preview -> EditableWorld ("Generate & Edit").
	const bool bBaked = EditorMode->BakePreviewToEditableWorld();
	TestTrue(TEXT("BakePreviewToEditableWorld erfolgreich"), bBaked);
	TestTrue(TEXT("bPreviewBaked == true nach Bake"), EditorMode->IsPreviewBaked());
	TestEqual(TEXT("EditableWorld hat 8 Chunks nach Bake"), EditableWorld->GetChunkSpatialHash().Num(), 8);

	UWormVoxelChunkComponent* PreviewCenter = PreviewWorld->GetChunkAtIndex(FIntVector::ZeroValue);
	UWormVoxelChunkComponent* EditableCenter = EditableWorld->GetChunkAtIndex(FIntVector::ZeroValue);
	if (TestTrue(TEXT("Center-Chunks vorhanden"), PreviewCenter != nullptr && EditableCenter != nullptr))
	{
		float PrevD = 0.0f, EditD = 0.0f;
		int32 PrevM = 0, EditM = 0;
		PreviewCenter->GetVoxelDensity(4, 4, 4, PrevD, PrevM);
		EditableCenter->GetVoxelDensity(4, 4, 4, EditD, EditM);
		TestEqual(TEXT("Gebakene Dichte stimmt exakt mit Preview ueberein"), EditD, PrevD);
		TestEqual(TEXT("Gebakene MaterialId stimmt exakt mit Preview ueberein"), EditM, PrevM);

		// 4. Sculpting auf EditableWorld veraendert EditableWorld, nicht PreviewWorld.
		const FVector SculptPos = EditableCenter->LocalVoxelToWorld(4, 4, 4);
		EditableCenter->SetVoxelDensity(4, 4, 4, -2.0f, 1);
		PreviewCenter->SetVoxelDensity(4, 4, 4, -2.0f, 1);

		const bool bSculpted = EditorMode->SculptAtWorldPos(SculptPos, 100.0f, false);
		TestTrue(TEXT("SculptAtWorldPos erfolgreich"), bSculpted);

		float EditAfter = 0.0f, PrevAfter = 0.0f;
		EditableCenter->GetVoxelDensity(4, 4, 4, EditAfter, EditM);
		PreviewCenter->GetVoxelDensity(4, 4, 4, PrevAfter, PrevM);
		TestTrue(TEXT("Sculpt traegt EditableWorld ab"), EditAfter > -2.0f);
		TestEqual(TEXT("PreviewWorld bleibt vom Sculpt unberuehrt"), PrevAfter, -2.0f);
	}

	// 5. SaveCustomMap (.wmap) & ExportToMod (mod.json + .wmap) prüfen + aufräumen.
	const FString TestMapName = TEXT("__TestRandomMapPreview__");
	FString SavedWmapPath;
	const bool bSaved = EditorMode->SaveCustomMap(TestMapName, SavedWmapPath);
	TestTrue(TEXT("SaveCustomMap erfolgreich"), bSaved);
	TestTrue(TEXT(".wmap Datei existiert"), IFileManager::Get().FileExists(*SavedWmapPath));

	FString ExportModDir;
	const bool bExported = EditorMode->ExportToMod(TestMapName, ExportModDir);
	TestTrue(TEXT("ExportToMod erfolgreich"), bExported);
	TestTrue(TEXT("mod.json existiert"), IFileManager::Get().FileExists(*(ExportModDir / TEXT("mod.json"))));

	IFileManager::Get().Delete(*SavedWmapPath);
	IFileManager::Get().DeleteDirectory(*ExportModDir, false, true);

	EditorMode->Destroy();
	TestWorld->DestroyWorld(false);
	return true;
}

#endif // !UE_BUILD_SHIPPING
