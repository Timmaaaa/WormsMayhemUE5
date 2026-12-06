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
    saved = les.save_current_level()
    lines.append(f"save: {saved}")

with open(REPORT, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))