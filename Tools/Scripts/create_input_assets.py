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
INPUT_DIR = os.path.join(CONTENT_DIR, "Input")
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
    unreal.log(f"[ENSURE] Creating {asset_path} (name={name}, folder={folder})")

    # UE 5.8 commandlet: Source-Control-CheckOut (Git) blockiert create_asset.
    # SystemLibrary.disable_source_control() umgeht das im Headless-Kontext.
    try:
        unreal.SystemLibrary.disable_source_control()
    except Exception:
        pass

    result = AT.create_asset(name, folder, asset_class, factory)
    if result:
        unreal.log(f"[ENSURE] Created successfully: {asset_path}")
        return result

    unreal.log_error(f"[ENSURE] FAILED to create: {asset_path} (result={result})")
    return result


def save(asset_path):
    # only_if_is_dirty=False: map_key/unmap_all-Aenderungen sind in UE 5.8 nicht
    # zulaessig verlaesslich als dirty markiert; Force-Save garantiert Persistenz.
    EAL.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log(f"Saved (forced): {asset_path}")


def dump_mappings(imc, label):
    """Liest die Mapping-Property zurueck und loggt Anzahl + Details (In-Memory)."""
    mappings = None
    for prop in ("default_key_mappings", "mappings"):
        try:
            mappings = imc.get_editor_property(prop)
            if mappings is not None:
                unreal.log(f"[DUMP] {label}.{prop}: {len(mappings)} Eintraege")
                break
        except Exception as exc:
            unreal.log_warning(f"[DUMP] {label}.{prop} nicht lesbar: {exc}")
    if not mappings:
        unreal.log_error(f"[DUMP] {label}: KEINE Mappings in memory!")
        return
    for entry in mappings:
        try:
            key = entry.key
            action = entry.action
            mods = entry.modifiers
            key_name = key.key_name if key else "?"
            action_name = action.get_name() if action else "None"
            unreal.log(f"[DUMP]   {action_name} -> {key_name} (mods={len(mods) if mods else 0})")
        except Exception as exc:
            unreal.log_warning(f"[DUMP]   entry unlesbar: {exc} | repr={entry!r}")


def verify_on_disk(asset_name, tokens):
    """Byte-Scan der gespeicherten .uasset-Datei auf erwartete Namens-Tokens."""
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
        # Swizzle YXZ ist load-bearing: es teilt Enhanced Input mit, welche
        # Achsenkomponente (X vs Y) jede Taste fuellt. Ohne Swizzle fuellen
        # alle Keys dieselbe Komponente → RawAxis=(1,0) fuer WASD.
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
        dump_mappings(imc, "IMC_WormDefault")
        save(path)
    imcs["Default"] = imc

    # IMC_WormAim
    path = f"{INPUT_PATH}/IMC_WormAim"
    factory = unreal.InputMappingContext_Factory()
    imc = ensure_asset(path, factory, unreal.InputMappingContext)
    if imc:
        imc.unmap_all()
        # Bugfix 2026-12-10: WASD muss auch im Aim-Kontext gemappt sein —
        # ohne diese Mappings ist die Bewegung tot, sobald IMC_WormAim
        # aktiv ist (IA_Move feuert dann nicht mehr).
        ia_move = actions.get("IA_Move")
        map_with_modifiers(imc, ia_move, "W", [make_swizzle_yxz()])
        map_with_modifiers(imc, ia_move, "S", [make_swizzle_yxz(), make_negate()])
        map_with_modifiers(imc, ia_move, "D")
        map_with_modifiers(imc, ia_move, "A", [make_negate()])
        map_with_modifiers(imc, actions.get("IA_Look"), "Mouse2D")
        for action_name, key_name in [("IA_ToggleAim", "RightMouseButton"), ("IA_ChargeFire", "LeftMouseButton"), ("IA_CycleWeapon", "Tab")]:
            map_with_modifiers(imc, actions.get(action_name), key_name)
        dump_mappings(imc, "IMC_WormAim")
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
        dump_mappings(imc, "IMC_WormNinjaRope")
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

    # Verifikation: value_type + gespeicherte Tokens pruefen.
    ia_move = actions.get("IA_Move")
    if ia_move:
        try:
            unreal.log(f"[VERIFY] IA_Move.value_type = {ia_move.get_editor_property('value_type')}")
        except Exception as exc:
            unreal.log_warning(f"[VERIFY] IA_Move.value_type nicht lesbar: {exc}")
    verify_on_disk("IA_Move", ["InputAction", "value_type"])
    verify_on_disk("IMC_WormDefault", [
        "IA_Move", "IA_Look", "IA_Jump", "IA_ToggleAim", "IA_ChargeFire",
        "IA_RopeLength", "IA_DetachRope", "IA_Jetpack", "IA_Parachute",
        "IA_CycleWeapon", "IA_SkipTurn",
        "SpaceBar", "RightMouseButton", "Mouse2D", "Swizzle", "Negate"])
    verify_on_disk("IMC_WormAim", ["IA_Move", "IA_Look", "IA_ToggleAim", "IA_ChargeFire", "IA_CycleWeapon", "Mouse2D", "Swizzle", "Negate"])
    verify_on_disk("IMC_WormNinjaRope", ["IA_DetachRope", "IA_RopeLength", "MouseWheelAxis"])
    verify_on_disk("DA_WormInputConfig", ["IA_Move", "IMC_WormDefault", "IMC_WormAim", "IMC_WormNinjaRope", "WormInputConfig"])

    unreal.log("=== create_input_assets.py DONE ===")


# UE Python-Commandlet: main() explizit aufrufen.
main()