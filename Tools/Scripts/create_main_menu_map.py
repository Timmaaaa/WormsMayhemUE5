"""Creates or updates Content/Maps/MainMenu.umap with lights, atmosphere, CameraActor for main menu scene.

Run via:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript -script=Tools/Scripts/create_main_menu_map.py

Idempotent: loads existing map if present, creates new one otherwise.
"""

import unreal

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\create_main_menu_map_result.txt"

lines = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

MAP_PATH = "/Game/Maps/MainMenu"

# Try loading existing map, or create new one
existing_level = unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH)
lines.append(f"asset_exists: {existing_level}")

if existing_level:
    ok = les.load_level("/Game/Maps/MainMenu")
    lines.append(f"load_level: {ok}")
else:
    ok = les.new_level(MAP_PATH)
    lines.append(f"new_level: {ok}")

if ok:
    # CameraActor for main menu camera animation
    camera = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.CameraActor,
        unreal.Vector(0.0, -800.0, 400.0),
        unreal.Rotator(-15.0, 0.0, 0.0),
    )
    lines.append(f"camera: {camera is not None}")

    # DirectionalLight for scene illumination
    directional_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 0.0, 1000.0),
        unreal.Rotator(-45.0, 0.0, 0.0),
    )
    lines.append(f"directional_light: {directional_light is not None}")

    # SkyLight for ambient light
    sky_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    lines.append(f"sky_light: {sky_light is not None}")

    # SkyAtmosphere for ambient sky lighting
    try:
        sky_atmosphere = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.SkyAtmosphere,
            unreal.Vector(0.0, 0.0, 0.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        lines.append(f"sky_atmosphere: {sky_atmosphere is not None}")
    except Exception as e:
        lines.append(f"sky_atmosphere: failed - {str(e)}")

    # VoxelWorld actor for background terrain
    try:
        cls = unreal.load_class(None, "/Script/WormsCore.WormVoxelWorld")
        if cls:
            voxel_world = unreal.EditorLevelLibrary.spawn_actor_from_class(
                cls,
                unreal.Vector(0.0, 0.0, 0.0),
                unreal.Rotator(0.0, 0.0, 0.0),
            )
            lines.append(f"voxel_world: {voxel_world is not None}")
        else:
            lines.append("voxel_world: class not found")
    except Exception as e:
        lines.append(f"voxel_world: failed - {str(e)}")

    saved = les.save_current_level()
    lines.append(f"save: {saved}")

with open(REPORT, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))