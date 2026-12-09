"""Creates Content/Maps/TestIsland.umap with a PlayerStart, headless.

Run via:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript -script=Tools/Scripts/create_test_map.py

Note: pythonscript commandlet swallows stdout under -stdout on Windows;
results are mirrored to Saved/probe_result.txt for verification.
"""

import unreal

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\create_test_map_result.txt"

lines = []
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

ok = les.new_level("/Game/Maps/TestIsland")
lines.append(f"new_level: {ok}")

if ok:
    player_start = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.PlayerStart,
        unreal.Vector(0.0, 0.0, 110.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    lines.append(f"player_start: {player_start is not None}")

    # DirectionalLight for scene illumination (P5.1: black screen fix)
    directional_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 0.0, 1000.0),
        unreal.Rotator(-45.0, 0.0, 0.0),
    )
    lines.append(f"directional_light: {directional_light is not None}")

    # SkyLight for ambient light (P5.1: black screen fix)
    sky_light = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    lines.append(f"sky_light: {sky_light is not None}")

    # SkyAtmosphere for ambient sky lighting (P5.1: black screen fix)
    sky_atmosphere = unreal.EditorLevelLibrary.spawn_actor_from_class(
        unreal.SkyAtmosphere,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    lines.append(f"sky_atmosphere: {sky_atmosphere is not None}")

    # VoxelWorld actor for terrain (WormGameMode will initialize it)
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