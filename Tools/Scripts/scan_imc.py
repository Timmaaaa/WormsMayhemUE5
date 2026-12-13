"""Dumpt IMC-Key-Mappings robust: iteriert alle Attribute der MappingData-Struktur.

Run headless:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript
      -script="<repo>/Tools/Scripts/scan_imc.py" -unattended -nopause
"""
import unreal

EAL = unreal.EditorAssetLibrary


def dump_object_tree(obj, depth=0, max_depth=3):
    if depth > max_depth or obj is None:
        return
    pad = "  " * depth
    try:
        attrs = dir(obj)
    except Exception:
        return
    for attr in attrs:
        if attr.startswith("_"):
            continue
        try:
            val = getattr(obj, attr)
        except Exception:
            continue
        if callable(val):
            continue
        tname = type(val).__name__
        if tname in ("int", "float", "bool", "str", "NoneType"):
            unreal.log(f"[SCAN] {pad}{attr} = {val!r}")
        elif "Array" in tname or "list" in tname.lower():
            try:
                n = len(val)
            except Exception:
                n = "?"
            unreal.log(f"[SCAN] {pad}{attr} [{tname}] len={n}")
            if n not in (0, "?"):
                dump_object_tree(val, depth + 1, max_depth)
        else:
            unreal.log(f"[SCAN] {pad}{attr} ({tname})")
            if depth < max_depth:
                dump_object_tree(val, depth + 1, max_depth)


for imc_name in ("IMC_WormDefault", "IMC_WormAim_FIXED"):
    path = f"/Game/Input/{imc_name}"
    if not EAL.does_asset_exist(path):
        unreal.log_warning(f"[SCAN] {imc_name}: existiert NICHT")
        continue
    imc = EAL.load_asset(path)
    if imc is None:
        unreal.log_error(f"[SCAN] {imc_name}: load_asset=None")
        continue
    unreal.log(f"[SCAN] ===== {imc_name} =====")
    try:
        dkm = imc.get_editor_property("default_key_mappings")
    except Exception as exc:
        unreal.log_error(f"[SCAN] {imc_name}: default_key_mappings Fehler: {exc}")
        continue
    dump_object_tree(dkm, max_depth=4)