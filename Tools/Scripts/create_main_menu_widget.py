"""Creates Blueprint asset for UWormMainMenuWidget with basic button widgets.

Run via:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript -script=Tools/Scripts/create_main_menu_widget.py

Idempotent: loads existing BP if present, creates new one otherwise.
"""

import unreal

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\create_main_menu_widget_result.txt"

lines = []

BP_PATH = "/Game/UI/WBP_WormMainMenu"

# Check if BP already exists
existing = unreal.EditorAssetLibrary.does_asset_exist(BP_PATH)
lines.append(f"asset_exists: {existing}")

if existing:
    # Load existing BP
    bp = unreal.EditorAssetLibrary.load_asset(BP_PATH)
    lines.append(f"loaded_existing_bp: {bp is not None}")
else:
    # Create new BP from parent class UWormMainMenuWidget
    parent_class = unreal.load_class(None, "/Script/WormsCore.WormMainMenuWidget")
    lines.append(f"parent_class: {parent_class is not None}")

    if parent_class:
        # Ensure /Game/UI directory exists
        if not unreal.EditorAssetLibrary.does_directory_exist("/Game/UI"):
            unreal.EditorAssetLibrary.make_directory("/Game/UI")
            lines.append("created /Game/UI directory")

        # Factory to create Widget Blueprint
        factory = unreal.WidgetBlueprintFactory()
        factory.set_editor_property("parent_class", parent_class)

        # Create asset
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        new_asset = asset_tools.create_asset(
            asset_name="WBP_WormMainMenu",
            package_path="/Game/UI",
            asset_class=unreal.WidgetBlueprint,
            factory=factory
        )
        lines.append(f"created_bp: {new_asset is not None}")

        if new_asset:
            # Save
            asset_path = new_asset.get_path_name()
            saved = unreal.EditorAssetLibrary.save_asset(asset_path)
            lines.append(f"saved: {saved}")
    else:
        lines.append("ERROR: parent class not found")

with open(REPORT, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))