"""
Rebuild IMC_WormDefault_FIXED / IMC_WormAim_FIXED with correct WASD mappings.

Root cause: previous live-editor session saved the FIXED IMC assets WITHOUT
any WASD key mappings (byte-scan of the .uasset files on disk showed no
Swizzle/Negate modifier tokens and no W/A/S/D key names — only SpaceBar and
mouse buttons survived). At runtime therefore no WASD keys were bound at all.

Fix strategy (same approach that successfully persisted mappings into
IMC_WormNinjaRope.uasset earlier):
1. Delete old FIXED assets.
2. Recreate via unreal.new_object + SystemLibrary.save_object.
3. map_key() every binding, set modifier structs
   (InputModifierSwizzleAxis YXZ / InputModifierNegate) via
   set_editor_property("modifiers", [...]).
4. Save with only_if_is_dirty=False.
5. Byte-scan the written .uasset files and assert token presence.

Run headless:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript
      -script="<repo>/Tools/Scripts/rebuild_fixed_imcs.py"
"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
INPUT_PATH = "/Game/Input"
INPUT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "Content", "Input"))

ACTION_NAMES = [
    "IA_Move", "IA_Look", "IA_Jump", "IA_ToggleAim", "IA_FireRope",
    "IA_RopeLength", "IA_Jetpack", "IA_Parachute", "IA_CycleWeapon",
    "IA_ChargeFire", "IA_DetachRope", "IA_SkipTurn",
]


def load_actions():
    actions = {}
    for name in ACTION_NAMES:
        path = f"{INPUT_PATH}/{name}"
        if EAL.does_asset_exist(path):
            actions[name] = EAL.load_asset(path)
        else:
            unreal.log_error(f"MISSING action: {name}")
    unreal.log(f"[REBUILD] Loaded {len(actions)}/{len(ACTION_NAMES)} actions")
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


def map_move_wasd(imc, actions):
    """W = Swizzle YXZ (X->Y so Y-axis action sees it), S = Swizzle + Negate,
    D = plain X, A = Negate X."""
    m = imc.map_key(actions["IA_Move"], make_key("W"))
    m.set_editor_property("modifiers", [make_swizzle_yxz()])

    m = imc.map_key(actions["IA_Move"], make_key("S"))
    m.set_editor_property("modifiers", [make_swizzle_yxz(), make_negate()])

    imc.map_key(actions["IA_Move"], make_key("D"))

    m = imc.map_key(actions["IA_Move"], make_key("A"))
    m.set_editor_property("modifiers", [make_negate()])


def create_imc(asset_path, friendly_name):
    if EAL.does_asset_exist(asset_path):
        EAL.delete_asset(asset_path)
        unreal.log(f"[REBUILD] Deleted old {asset_path}")
    imc = unreal.new_object(unreal.InputMappingContext)
    imc.set_editor_property("friendly_name", unreal.Text(friendly_name))
    unreal.SystemLibrary.save_object(imc, asset_path, False)
    loaded = EAL.load_asset(asset_path)
    if loaded is None:
        raise RuntimeError(f"Failed to create/load {asset_path}")
    loaded.unmap_all()
    return loaded


def build_default_imc(actions):
    path = f"{INPUT_PATH}/IMC_WormDefault_FIXED"
    imc = create_imc(path, "WormDefault")

    map_move_wasd(imc, actions)
    imc.map_key(actions["IA_Look"], make_key("Mouse2D"))

    for action_name, key_name in [
        ("IA_Jump", "SpaceBar"),
        ("IA_ToggleAim", "RightMouseButton"),
        ("IA_ChargeFire", "LeftMouseButton"),
        ("IA_FireRope", "E"),
        ("IA_DetachRope", "E"),
        ("IA_Jetpack", "Q"),
        ("IA_Parachute", "F"),
        ("IA_CycleWeapon", "Tab"),
        ("IA_SkipTurn", "X"),
    ]:
        imc.map_key(actions[action_name], make_key(key_name))

    EAL.save_loaded_asset(imc)
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"[REBUILD] Saved {path}")


def build_aim_imc(actions):
    path = f"{INPUT_PATH}/IMC_WormAim_FIXED"
    imc = create_imc(path, "WormAim")

    map_move_wasd(imc, actions)
    imc.map_key(actions["IA_Look"], make_key("Mouse2D"))

    for action_name, key_name in [
        ("IA_ToggleAim", "RightMouseButton"),
        ("IA_ChargeFire", "LeftMouseButton"),
        ("IA_CycleWeapon", "Tab"),
    ]:
        imc.map_key(actions[action_name], make_key(key_name))

    EAL.save_loaded_asset(imc)
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"[REBUILD] Saved {path}")


def verify_on_disk(asset_name, tokens):
    path = os.path.join(INPUT_DIR, asset_name + ".uasset")
    with open(path, "rb") as fh:
        data = fh.read()
    missing = [tok for tok in tokens if tok.encode("ascii") not in data]
    if missing:
        unreal.log_error(f"[VERIFY FAIL] {asset_name}.uasset ({len(data)} B) missing: {', '.join(missing)}")
        return False
    unreal.log(f"[VERIFY OK] {asset_name}.uasset ({len(data)} B): all {len(tokens)} tokens present")
    return True


def main():
    unreal.log("=== rebuild_fixed_imcs.py ===")
    actions = load_actions()
    if len(actions) < 12:
        unreal.log_error("[REBUILD] Not all actions loaded — abort")
        return

    build_default_imc(actions)
    build_aim_imc(actions)

    ok1 = verify_on_disk("IMC_WormDefault_FIXED",
                         ["IA_Move", "IA_Look", "IA_Jump", "Swizzle", "Negate"])
    ok2 = verify_on_disk("IMC_WormAim_FIXED",
                         ["IA_Move", "IA_Look", "Swizzle", "Negate"])
    if ok1 and ok2:
        unreal.log("=== rebuild_fixed_imcs.py DONE: SUCCESS ===")
    else:
        unreal.log_error("=== rebuild_fixed_imcs.py DONE: VERIFICATION FAILED ===")


main()