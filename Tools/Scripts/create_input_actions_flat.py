import unreal
import os

CONTENT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content")
INPUT_DIR = os.path.join(CONTENT_DIR, "Input")
INPUT_PATH = "/Game/Input"
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()

unreal.log("=== START ===")

# Erstelle alle InputActions
defs = [
    ("IA_Move", unreal.InputActionValueType.AXIS2D),
    ("IA_Look", unreal.InputActionValueType.AXIS2D),
    ("IA_Jump", unreal.InputActionValueType.BOOLEAN),
    ("IA_ToggleAim", unreal.InputActionValueType.BOOLEAN),
    ("IA_FireRope", unreal.InputActionValueType.BOOLEAN),
    ("IA_RopeLength", unreal.InputActionValueType.AXIS1D),
    ("IA_Jetpack", unreal.InputActionValueType.BOOLEAN),
    ("IA_Parachute", unreal.InputActionValueType.BOOLEAN),
    ("IA_CycleWeapon", unreal.InputActionValueType.BOOLEAN),
    ("IA_ChargeFire", unreal.InputActionValueType.BOOLEAN),
    ("IA_DetachRope", unreal.InputActionValueType.BOOLEAN),
    ("IA_SkipTurn", unreal.InputActionValueType.BOOLEAN),
]

actions = {}
for name, vtype in defs:
    path = f"{INPUT_PATH}/{name}"
    if EAL.does_asset_exist(path):
        unreal.log(f"Loading existing: {name}")
        ia = EAL.load_asset(path)
    else:
        unreal.log(f"Creating new: {name}")
        factory = unreal.InputAction_Factory()
        ia = AT.create_asset(name, "/Game/Input", unreal.InputAction, factory)
    
    if ia:
        ia.set_editor_property("value_type", vtype)
        EAL.save_asset(path, only_if_is_dirty=False)
        unreal.log(f"Saved: {name}")
    else:
        unreal.log_error(f"FAILED: {name}")
    
    actions[name] = ia

unreal.log(f"Created {len(actions)} input actions")
unreal.log("=== END ===")