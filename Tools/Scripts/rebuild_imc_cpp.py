"""Repariert IMC_WormDefault + IMC_WormAim + DA_WormInputConfig via UE-Editor-Python.

Kontext: Python map_key() liefert eine KOPIE des Mappings — Modifier-Setzen auf
dem Rueckgabewert verpufft. Korrekter Weg (UE 5.8):
    mappings = imc.get_editor_property("default_key_mappings").mappings  # ArrayProperty
    mapping = imc.map_key(action, key)  # nur zum Anlegen
    # dann Index des neuen Elements suchen und direkt am Array-Element modifizieren.

Danach: DA_WormInputConfig-Referenzen auf IMC_WormDefault / IMC_WormAim setzen
(die _FIXED/_NEW-Varianten werden nicht mehr referenziert).

Run headless:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript
      -script="<repo>/Tools/Scripts/rebuild_imc_cpp.py" -unattended -nopause
"""
import unreal

EAL = unreal.EditorAssetLibrary
INPUT_PATH = "/Game/Input"

ACTION_NAMES = [
    "IA_Move", "IA_Look", "IA_Jump", "IA_ToggleAim", "IA_FireRope",
    "IA_RopeLength", "IA_Jetpack", "IA_Parachute", "IA_CycleWeapon",
    "IA_ChargeFire", "IA_DetachRope", "IA_SkipTurn",
]


def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k


def make_swizzle_yxz(owner):
    mod = unreal.new_object(unreal.InputModifierSwizzleAxis, owner)
    mod.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
    return mod


def make_negate(owner):
    mod = unreal.new_object(unreal.InputModifierNegate, owner)
    mod.set_editor_property("b_x", True)
    mod.set_editor_property("b_y", True)
    mod.set_editor_property("b_z", True)
    return mod


def get_mappings_array(imc):
    """Liefert das Array der FEnhancedActionKeyMapping-Strukturen."""
    dkm = imc.get_editor_property("default_key_mappings")
    return dkm.get_editor_property("mappings")


def find_mapping_index(mappings, action, key_name):
    for i in range(len(mappings)):
        m = mappings[i]
        if m.action != action:
            continue
        try:
            if m.key.get_editor_property("key_name") == key_name:
                return i
        except Exception:
            pass
    return -1


def set_modifiers(imc, action, key_name, modifiers):
    """Setzt Modifier direkt am Array-Element (nicht auf der map_key-Kopie!)."""
    mappings = get_mappings_array(imc)
    idx = find_mapping_index(mappings, action, key_name)
    if idx < 0:
        unreal.log_error(f"[REPAIR] Mapping {action.get_name()}->{key_name} nicht gefunden")
        return False
    m = mappings[idx]
    m.set_editor_property("modifiers", modifiers)
    # Array-Element zurueckschreiben (Strukturen sind in Python-Kopien!).
    mappings[idx] = m
    unreal.log(f"[REPAIR] {action.get_name()}->{key_name}: {len(modifiers)} Modifier gesetzt")
    return True


def repair_imc(imc_path, actions, wasd_only=False):
    imc = EAL.load_asset(imc_path)
    if imc is None:
        unreal.log_error(f"[REPAIR] {imc_path} nicht ladbar")
        return False
    imc.unmap_all()

    # WASD mit Moddifiern.
    ia_move = actions["IA_Move"]
    imc.map_key(ia_move, make_key("W"))
    imc.map_key(ia_move, make_key("S"))
    imc.map_key(ia_move, make_key("D"))
    imc.map_key(ia_move, make_key("A"))

    owner = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem) if False else imc
    set_modifiers(imc, ia_move, "W", [make_swizzle_yxz(imc)])
    set_modifiers(imc, ia_move, "S", [make_swizzle_yxz(imc), make_negate(imc)])
    # D bleibt ohne Modifier.
    set_modifiers(imc, ia_move, "A", [make_negate(imc)])

    # Rest-Mappings (auserhalb WASD).
    imc.map_key(actions["IA_Look"], make_key("Mouse2D"))
    if not wasd_only:
        for action_name, key_name in [
            ("IA_RopeLength", "MouseWheelAxis"),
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

    EAL.save_asset(imc_path, only_if_is_dirty=False)
    unreal.log(f"[REPAIR] {imc_path} gespeichert")
    return True


def verify_tokens(asset_name, required, forbidden=()):
    import os
    path = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "Content", "Input", asset_name + ".uasset"))
    with open(path, "rb") as fh:
        data = fh.read()
    missing = [t for t in required if t.encode("ascii") not in data]
    found_forbidden = [t for t in forbidden if t.encode("ascii") in data]
    if missing:
        unreal.log_error(f"[VERIFY] {asset_name}: FEHLT {missing}")
        return False
    if found_forbidden:
        unreal.log_error(f"[VERIFY] {asset_name}: UERASCHEND GEFUNDEN {found_forbidden}")
        return False
    unreal.log(f"[VERIFY] {asset_name}: OK ({len(data)} B)")
    return True


def main():
    actions = {}
    for name in ACTION_NAMES:
        p = f"{INPUT_PATH}/{name}"
        if EAL.does_asset_exist(p):
            actions[name] = EAL.load_asset(p)
        else:
            unreal.log_error(f"[REPAIR] Action fehlt: {name}")
    if len(actions) < len(ACTION_NAMES):
        unreal.log_error("[REPAIR] Nicht alle Actions geladen — Abbruch")
        return

    ok = True
    ok &= repair_imc(f"{INPUT_PATH}/IMC_WormDefault", actions)
    ok &= repair_imc(f"{INPUT_PATH}/IMC_WormAim", actions, wasd_only=False)

    # DA-Referenzen auf die reparierten IMCs setzen.
    da_path = f"{INPUT_PATH}/DA_WormInputConfig"
    da = EAL.load_asset(da_path)
    if da:
        da.set_editor_property("DefaultMappingContext", EAL.load_asset(f"{INPUT_PATH}/IMC_WormDefault"))
        da.set_editor_property("AimMappingContext", EAL.load_asset(f"{INPUT_PATH}/IMC_WormAim"))
        da.set_editor_property("NinjaRopeMappingContext", EAL.load_asset(f"{INPUT_PATH}/IMC_WormNinjaRope"))
        EAL.save_asset(da_path, only_if_is_dirty=False)
        unreal.log("[REPAIR] DA_WormInputConfig auf IMC_WormDefault/IMC_WormAim verdrahtet")
    else:
        unreal.log_error("[REPAIR] DA_WormInputConfig nicht ladbar")
        ok = False

    # Byte-Verify: Modifier-Klassen muessen im Namenstext der .uasset stehen.
    ok &= verify_tokens("IMC_WormDefault", ["IA_Move", "Swizzle", "Negate", "SpaceBar"])
    ok &= verify_tokens("IMC_WormAim", ["IA_Move", "Swizzle", "Negate"])
    ok &= verify_tokens("DA_WormInputConfig", ["IMC_WormDefault", "IMC_WormAim"])

    if ok:
        unreal.log("=== rebuild_imc_cpp.py DONE: SUCCESS ===")
    else:
        unreal.log_error("=== rebuild_imc_cpp.py DONE: FAILED ===")


main()