"""
Erzeugt Enhanced-Input-Assets (Actions, IMCs, DataAsset) fuer WormsMayhemUE5.
Headless via UnrealEditor-Cmd.exe mit PythonScriptPlugin.

Assets:
  Content/Input/IA_*.uasset  - 11 InputActions
  Content/Input/IMC_WormDefault.uasset
  Content/Input/IMC_WormAim.uasset
  Content/Input/IMC_WormNinjaRope.uasset
  Content/Input/DA_WormInputConfig.uasset
"""

import unreal
import os

CONTENT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content")
INPUT_PATH = "/Game/Input"
EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()


def ensure_asset(asset_path, factory, asset_class):
    """Create asset if it doesn't exist. Returns the asset object."""
    if EAL.does_asset_exist(asset_path):
        unreal.log(f"Exists: {asset_path}")
        return EAL.load_asset(asset_path)
    name = asset_path.rsplit("/", 1)[-1]
    folder = asset_path.rsplit("/", 1)[0]
    result = AT.create_asset(name, folder, asset_class, factory)
    if result:
        unreal.log(f"Created: {asset_path}")
    else:
        unreal.log_error(f"FAILED to create: {asset_path}")
    return result


def save(asset_path):
    EAL.save_asset(asset_path)
    unreal.log(f"Saved: {asset_path}")


def create_input_actions():
    """Create all InputAction assets. Returns dict of name->action."""
    actions = {}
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

    for name, vtype in defs:
        path = f"{INPUT_PATH}/{name}"
        factory = unreal.InputAction_Factory()
        ia = ensure_asset(path, factory, unreal.InputAction)
        if ia:
            ia.set_editor_property("value_type", vtype)
            save(path)
        actions[name] = ia

    return actions


def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k


def make_swizzle_yxz():
    mod = unreal.InputModifierSwizzleAxis()
    mod.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    return mod


def make_negate():
    return unreal.InputModifierNegate()


def map_with_modifiers(imc, ia, key_name, modifiers=None):
    if not ia:
        return
    mapping = imc.map_key(ia, make_key(key_name))
    if modifiers:
        mapping.set_editor_property("modifiers", modifiers)
    unreal.log(f"Mapped {ia.get_name()} -> {key_name} (mods={len(modifiers) if modifiers else 0})")


def create_imcs(actions):
    """Create IMC assets with key mappings. Returns dict of name->imc."""
    imcs = {}

    # IMC_WormDefault
    path = f"{INPUT_PATH}/IMC_WormDefault"
    factory = unreal.InputMappingContext_Factory()
    imc = ensure_asset(path, factory, unreal.InputMappingContext)
    if imc:
        imc.unmap_all()
        ia_move = actions.get("IA_Move")
        map_with_modifiers(imc, ia_move, "W", [make_swizzle_yxz()])
        map_with_modifiers(imc, ia_move, "S", [make_swizzle_yxz(), make_negate()])
        map_with_modifiers(imc, ia_move, "D")
        map_with_modifiers(imc, ia_move, "A", [make_negate()])

        map_with_modifiers(imc, actions.get("IA_Look"), "Mouse2D")
        map_with_modifiers(imc, actions.get("IA_RopeLength"), "MouseWheelAxis")

        mappings = [
            ("IA_Jump", "SpaceBar"),
            ("IA_ToggleAim", "RightMouseButton"),
            ("IA_ChargeFire", "LeftMouseButton"),
            ("IA_FireRope", "E"),
            ("IA_DetachRope", "E"),
            ("IA_Jetpack", "Q"),
            ("IA_Parachute", "F"),
            ("IA_CycleWeapon", "Tab"),
            ("IA_SkipTurn", "X"),
        ]
        for action_name, key_name in mappings:
            map_with_modifiers(imc, actions.get(action_name), key_name)
        save(path)
    imcs["Default"] = imc

    # IMC_WormAim
    path = f"{INPUT_PATH}/IMC_WormAim"
    factory = unreal.InputMappingContext_Factory()
    imc = ensure_asset(path, factory, unreal.InputMappingContext)
    if imc:
        imc.unmap_all()
        map_with_modifiers(imc, actions.get("IA_Look"), "Mouse2D")
        for action_name, key_name in [("IA_ToggleAim", "RightMouseButton"), ("IA_ChargeFire", "LeftMouseButton"), ("IA_CycleWeapon", "Tab")]:
            map_with_modifiers(imc, actions.get(action_name), key_name)
        save(path)
    imcs["Aim"] = imc

    # IMC_WormNinjaRope
    path = f"{INPUT_PATH}/IMC_WormNinjaRope"
    factory = unreal.InputMappingContext_Factory()
    imc = ensure_asset(path, factory, unreal.InputMappingContext)
    if imc:
        imc.unmap_all()
        map_with_modifiers(imc, actions.get("IA_RopeLength"), "MouseWheelAxis")
        for action_name, key_name in [("IA_FireRope", "E"), ("IA_DetachRope", "E")]:
            map_with_modifiers(imc, actions.get(action_name), key_name)
        save(path)
    imcs["NinjaRope"] = imc

    return imcs


def create_input_config(imcs, actions):
    """Create DA_WormInputConfig data asset."""
    path = f"{INPUT_PATH}/DA_WormInputConfig"

    config_class = unreal.load_class(None, "/Script/WormsCore.WormInputConfig")
    if not config_class:
        unreal.log_error("Could not load WormInputConfig class")
        return None

    factory = unreal.DataAssetFactory()
    config = ensure_asset(path, factory, config_class)
    if not config:
        return None

    # Set context references.
    if imcs.get("Default"):
        config.set_editor_property("DefaultMappingContext", imcs["Default"])
    if imcs.get("Aim"):
        config.set_editor_property("AimMappingContext", imcs["Aim"])
    if imcs.get("NinjaRope"):
        config.set_editor_property("NinjaRopeMappingContext", imcs["NinjaRope"])

    # Set action references.
    prop_map = {
        "MoveAction": "IA_Move",
        "LookAction": "IA_Look",
        "JumpAction": "IA_Jump",
        "AimToggleAction": "IA_ToggleAim",
        "WeaponCycleAction": "IA_CycleWeapon",
        "ChargeFireAction": "IA_ChargeFire",
        "FireRopeAction": "IA_FireRope",
        "RopeLengthAdjustAction": "IA_RopeLength",
        "DetachRopeAction": "IA_DetachRope",
        "JetpackAction": "IA_Jetpack",
        "ParachuteAction": "IA_Parachute",
        "SkipTurnAction": "IA_SkipTurn",
    }
    for prop_name, action_name in prop_map.items():
        action = actions.get(action_name)
        if action:
            config.set_editor_property(prop_name, action)
            unreal.log(f"Set {prop_name} = {action_name}")

    save(path)
    return config


def main():
    unreal.log("=== create_input_assets.py ===")

    # Ensure /Game/Input/ directory exists on disk.
    input_dir = os.path.join(CONTENT_DIR, "Input")
    os.makedirs(input_dir, exist_ok=True)

    actions = create_input_actions()
    unreal.log(f"Created {len(actions)} input actions")

    imcs = create_imcs(actions)
    unreal.log(f"Created {len(imcs)} mapping contexts")

    config = create_input_config(imcs, actions)
    if config:
        unreal.log("Created DA_WormInputConfig")
    else:
        unreal.log_error("Failed to create DA_WormInputConfig")

    unreal.log("=== create_input_assets.py DONE ===")


if __name__ == "__main__":
    main()