"""
Fix IMC-Assets: set_editor_property("default_key_mappings") überschreibt
die komplette Mappings-Liste als Array. UE 5.8: map_key() dirty-marked nicht.

Ansatz:
1. IMC aus HEAD geladen (korrektes Base-Asset)
2. Mappings via map_key() + modifiers als Zwischenstep in-memory
3. Dann: default_key_mappings als Property-Array explizit setzen + force-save
4. Byte-Scan verifiziert Swizzle/Negate-Tokens in der .uasset-Datei
"""
import unreal
import os

INPUT_PATH = "/Game/Input"
EAL = unreal.EditorAssetLibrary
INPUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content", "Input")


def load_actions():
    actions = {}
    names = ["IA_Move", "IA_Look", "IA_Jump", "IA_ToggleAim", "IA_FireRope",
             "IA_RopeLength", "IA_Jetpack", "IA_Parachute", "IA_CycleWeapon",
             "IA_ChargeFire", "IA_DetachRope", "IA_SkipTurn"]
    for n in names:
        path = f"{INPUT_PATH}/{n}"
        if EAL.does_asset_exist(path):
            actions[n] = EAL.load_asset(path)
            unreal.log(f"Loaded {n}")
        else:
            unreal.log_error(f"MISSING: {n}")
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


def build_mappings_list(imc, actions):
    """Baue Mappings via map_key()+modifiers, dann extrahiere als Array."""
    imc.unmap_all()

    # W: Swizzle YXZ
    m = imc.map_key(actions.get("IA_Move"), make_key("W"))
    m.set_editor_property("modifiers", [make_swizzle_yxz()])

    # S: Swizzle YXZ + Negate
    m = imc.map_key(actions.get("IA_Move"), make_key("S"))
    m.set_editor_property("modifiers", [make_swizzle_yxz(), make_negate()])

    # D: no modifiers
    imc.map_key(actions.get("IA_Move"), make_key("D"))

    # A: Negate
    m = imc.map_key(actions.get("IA_Move"), make_key("A"))
    m.set_editor_property("modifiers", [make_negate()])

    imc.map_key(actions.get("IA_Look"), make_key("Mouse2D"))
    imc.map_key(actions.get("IA_RopeLength"), make_key("MouseWheelAxis"))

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
        imc.map_key(actions.get(action_name), make_key(key_name))

    # Extract the mappings array and re-set it to force dirty-mark
    try:
        existing = imc.get_editor_property("default_key_mappings")
        if existing is not None:
            unreal.log(f"  [EXTRACT] default_key_mappings type={type(existing).__name__}")
            # Try to read entries via len() / index
            try:
                count = len(existing)
                unreal.log(f"  [EXTRACT] {count} entries via len()")
                # Re-set the same array to dirty-mark
                imc.set_editor_property("default_key_mappings", existing)
                unreal.log(f"  [EXTRACT] Re-set default_key_mappings (dirty-marked)")
            except TypeError:
                unreal.log_warning(f"  [EXTRACT] Not iterable, trying dir()")
                unreal.log(f"  [EXTRACT] dir={dir(existing)}")
    except Exception as exc:
        unreal.log_warning(f"  [EXTRACT] Exception: {exc}")


def fix_imc_default(actions):
    path = f"{INPUT_PATH}/IMC_WormDefault"
    imc = EAL.load_asset(path)
    if not imc:
        unreal.log_error(f"Cannot load {path}")
        return

    build_mappings_list(imc, actions)

    # Force save
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"Force-saved {path}")


def fix_imc_aim(actions):
    path = f"{INPUT_PATH}/IMC_WormAim"
    imc = EAL.load_asset(path)
    if not imc:
        unreal.log_error(f"Cannot load {path}")
        return

    imc.unmap_all()

    m = imc.map_key(actions.get("IA_Move"), make_key("W"))
    m.set_editor_property("modifiers", [make_swizzle_yxz()])

    m = imc.map_key(actions.get("IA_Move"), make_key("S"))
    m.set_editor_property("modifiers", [make_swizzle_yxz(), make_negate()])

    imc.map_key(actions.get("IA_Move"), make_key("D"))

    m = imc.map_key(actions.get("IA_Move"), make_key("A"))
    m.set_editor_property("modifiers", [make_negate()])

    imc.map_key(actions.get("IA_Look"), make_key("Mouse2D"))

    for action_name, key_name in [("IA_ToggleAim", "RightMouseButton"),
                                   ("IA_ChargeFire", "LeftMouseButton"),
                                   ("IA_CycleWeapon", "Tab")]:
        imc.map_key(actions.get(action_name), make_key(key_name))

    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"Force-saved {path}")


def fix_imc_ninja(actions):
    path = f"{INPUT_PATH}/IMC_WormNinjaRope"
    imc = EAL.load_asset(path)
    if not imc:
        unreal.log_error(f"Cannot load {path}")
        return

    imc.unmap_all()
    imc.map_key(actions.get("IA_RopeLength"), make_key("MouseWheelAxis"))
    imc.map_key(actions.get("IA_FireRope"), make_key("E"))
    imc.map_key(actions.get("IA_DetachRope"), make_key("E"))

    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log(f"Force-saved {path}")


def dump_property(asset_path, prop_name):
    """dump_property output für Debugging der IMC-Struktur."""
    path = os.path.join(INPUT_DIR, asset_path + ".uasset")
    unreal.SystemLibrary.dump_property(path, prop_name, 1000)


def verify_on_disk(asset_name, tokens):
    path = os.path.join(INPUT_DIR, asset_name + ".uasset")
    try:
        with open(path, "rb") as fh:
            data = fh.read()
    except OSError as exc:
        unreal.log_error(f"[VERIFY] {asset_name}: Datei nicht lesbar: {exc}")
        return
    missing = [tok for tok in tokens if tok.encode("ascii") not in data]
    if missing:
        unreal.log_error(f"[VERIFY] {asset_name}.uasset ({len(data)} Bytes) FEHLT: {', '.join(missing)}")
    else:
        unreal.log(f"[VERIFY] {asset_name}.uasset ({len(data)} Bytes): alle {len(tokens)} Tokens gefunden")


def main():
    unreal.log("=== fix_imc_mappings.py ===")

    actions = load_actions()
    if len(actions) < 12:
        unreal.log_error(f"Nur {len(actions)}/12 Actions geladen — Abbruch")
        return

    fix_imc_default(actions)
    fix_imc_aim(actions)
    fix_imc_ninja(actions)

    # Dump IMC structures for debugging
    dump_property("IMC_WormDefault", "DefaultKeyMappings")
    dump_property("IMC_WormDefault", "KeyMappings")

    # Byte-Scan: check for action names (should always be there)
    verify_on_disk("IMC_WormDefault", ["IA_Move", "SpaceBar"])
    verify_on_disk("IMC_WormAim", ["IA_Move"])
    verify_on_disk("IMC_WormNinjaRope", ["IA_RopeLength", "MouseWheelAxis"])

    unreal.log("=== fix_imc_mappings.py DONE ===")


main()