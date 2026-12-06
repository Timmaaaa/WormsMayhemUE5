"""Creates Content/Weapons/DA_Weapon_Bazooka (UWormWeaponDefinition) headless.

Run via:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript -script=Tools/Scripts/create_bazooka_da.py

Note: pythonscript commandlet swallows stdout under -stdout on Windows;
results are mirrored to Saved/create_bazooka_da_result.txt for verification.
"""

import unreal

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\create_bazooka_da_result.txt"

lines = []


def log(msg):
    lines.append(str(msg))


log(f"InstancedStruct exposed: {hasattr(unreal, 'InstancedStruct')}")
log(f"WormCraterPayload exposed: {hasattr(unreal, 'WormCraterPayload')}")
log(f"WeaponDefinition exposed: {hasattr(unreal, 'WeaponDefinition')}")
log(f"WormProjectileBase exposed: {hasattr(unreal, 'WormProjectileBase')}")
log(f"Worm candidates: {[n for n in dir(unreal) if 'worm' in n.lower()]}")
log(f"Definition candidates: {[n for n in dir(unreal) if 'definition' in n.lower()]}")

try:
    weapon_def_class = getattr(unreal, "WeaponDefinition", None)
    if weapon_def_class is None:
        candidates = [getattr(unreal, n) for n in dir(unreal)
                      if "weapondefinition" in n.lower().replace("_", "")]
        weapon_def_class = candidates[0] if candidates else None
        log(f"resolved class: {weapon_def_class}")
    if weapon_def_class is None:
        raise RuntimeError("UWormWeaponDefinition not exposed to Python")

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_path = "/Game/Weapons/DA_Weapon_Bazooka"
    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    log(f"already exists: {exists}")

    factory_class = None
    for fname in ("DataAssetFactoryNew", "DataAssetFactory"):
        if hasattr(unreal, fname):
            factory_class = getattr(unreal, fname)
            break
    log(f"factory: {factory_class}")
    log(f"factory candidates: {[n for n in dir(unreal) if 'actory' in n and ('data' in n.lower() or 'primary' in n.lower())]}")
    log(f"AssetCreateHelpers: {hasattr(unreal, 'AssetCreateHelpers')}")

    if exists:
        da = unreal.EditorAssetLibrary.load_asset(asset_path)
    elif factory_class is not None:
        da = asset_tools.create_asset("DA_Weapon_Bazooka", "/Game/Weapons", weapon_def_class, factory_class())
    elif hasattr(unreal, "AssetCreateHelpers"):
        da = unreal.AssetCreateHelpers.asset_create("DA_Weapon_Bazooka", "/Game/Weapons", weapon_def_class)
    else:
        raise RuntimeError("no asset factory available")
    log(f"da: {da}")

    if da is not None:
        da.set_editor_property("display_name", unreal.Text(display_name="Bazooka"))
        if hasattr(unreal, "WormProjectileBase"):
            da.set_editor_property("projectile_class", unreal.WormProjectileBase)
        da.set_editor_property("wind_influence", 1.0)

        if hasattr(unreal, "InstancedStruct") and hasattr(unreal, "WormCraterPayload"):
            log(f"InstancedStruct names: {[n for n in dir(unreal) if 'instanced' in n.lower()]}")
            log(f"InstancedStruct members: {[m for m in dir(unreal.InstancedStruct) if not m.startswith('_')]}")

            crater = unreal.WormCraterPayload()
            crater.set_editor_property("crater_radius", 250.0)
            crater.set_editor_property("falloff_sharpness", 1.0)

            payloads = da.get_editor_property("on_detonate_payloads")

            # Versuch 1: Struct-Instanz direkt anhaengen (Auto-Konvertierung?)
            try:
                test_list = list(payloads)
                test_list.append(crater)
                payloads.append(crater)
                da.set_editor_property("on_detonate_payloads", payloads)
                log("direct append succeeded")
            except Exception as direct_err:
                log(f"direct append failed: {direct_err}")

                # Versuch 2: InstancedStruct-Wrapper explizit initialisieren
                ist = unreal.InstancedStruct()
                for method in dir(ist):
                    if method.startswith("_"):
                        continue
                    log(f"  ist.{method}")
                log("could not initialize InstancedStruct from Python")

        saved = unreal.EditorAssetLibrary.save_loaded_asset(da)
        log(f"saved: {saved}")
except Exception as e:
    log(f"ERROR: {e}")

with open(REPORT, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))