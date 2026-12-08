"""Sets DefaultPayloadName on all weapon DataAssets (Content/Weapons/).

Run via:
  UnrealEditor-Cmd.exe WormsMayhem.uproject -run=pythonscript -script=Tools/Scripts/set_weapon_default_payloads.py

FInstancedStruct payloads cannot be serialized into .uassets from Python; instead each
weapon DA stores the payload-builder name (DefaultPayloadName), which AWormGameMode::
PopulateWeaponPayloads() resolves to a real FInstancedStruct at runtime via
UWormPayloadRegistry (P2/P2.2). Results are mirrored to Saved/set_weapon_default_payloads_result.txt.
"""

import unreal

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\set_weapon_default_payloads_result.txt"

lines = []


def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))


# Weapon DA -> UWormPayloadRegistry builder name (must match RegisterBuiltinBuilders).
WEAPON_PAYLOAD_MAP = {
    "DA_Weapon_Bazooka": "Crater",
    "DA_Weapon_Rocket": "Crater",
    "DA_Weapon_Grenade": "Crater",
    "DA_Weapon_Bouncer": "Knockback",
    "DA_Weapon_Mine": "Knockback",
    "DA_Weapon_ClusterBomb": "Cluster",
    "DA_Weapon_Frag": "Cluster",
    "DA_Weapon_Flame": "Status",
}


def main():
    success = 0
    for asset_name, payload_name in WEAPON_PAYLOAD_MAP.items():
        asset_path = f"/Game/Weapons/{asset_name}"
        exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
        log(f"{asset_path}: exists={exists} payload={payload_name}")
        if not exists:
            log(f"  ERROR: {asset_path} not found")
            continue

        asset = unreal.EditorAssetLibrary.load_asset(asset_path)
        if asset is None:
            log(f"  ERROR: failed to load {asset_path}")
            continue

        current = asset.get_editor_property("default_payload_name")
        log(f"  current default_payload_name: '{current}'")
        asset.set_editor_property("default_payload_name", payload_name)
        saved = unreal.EditorAssetLibrary.save_loaded_asset(asset)
        log(f"  set -> '{payload_name}', saved={saved}")
        if saved:
            success += 1

    log(f"Updated {success}/{len(WEAPON_PAYLOAD_MAP)} weapon DataAssets")

    with open(REPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()