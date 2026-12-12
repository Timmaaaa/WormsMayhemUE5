import unreal
import os

unreal.log("=== START test_create_ia ===")

CONTENT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content")
INPUT_PATH = "/Game/Input"

# Prüfe ob IA_Move existiert
if unreal.EditorAssetLibrary.does_asset_exist(f"{INPUT_PATH}/IA_Move"):
    unreal.log("IA_Move exists in registry, loading...")
    ia = unreal.EditorAssetLibrary.load_asset(f"{INPUT_PATH}/IA_Move")
    if ia:
        unreal.log("IA_Move loaded successfully")
        unreal.log(f"IA_Move value_type: {ia.get_editor_property('value_type')}")
    else:
        unreal.log_error("Failed to load IA_Move")
else:
    unreal.log("IA_Move does not exist, creating...")
    factory = unreal.InputAction_Factory()
    at = unreal.AssetToolsHelpers.get_asset_tools()
    ia = at.create_asset("IA_Move", "/Game/Input", unreal.InputAction, factory)
    if ia:
        ia.set_editor_property("value_type", unreal.InputActionValueType.AXIS2D)
        unreal.EditorAssetLibrary.save_asset(f"{INPUT_PATH}/IA_Move", only_if_is_dirty=False)
        unreal.log("IA_Move created and saved")
    else:
        unreal.log_error("Failed to create IA_Move")

unreal.log("=== END test_create_ia ===")