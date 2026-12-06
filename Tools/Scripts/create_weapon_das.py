import unreal
import os

REPORT = r"D:\REPOSITORY\WormsMayhemUE5\Saved\create_weapon_das_result.txt"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

def create_weapon_da(asset_name, display_name, payload_type, projectile_class_path="/Script/WormsCore.WormProjectileBase", wind_influence=1.0):
    """Create a UWormWeaponDefinition DataAsset with specified payload."""
    asset_path = f"/Game/Weapons/{asset_name}"
    log(f"Creating {asset_path}...")

    editor_subsystem = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    log(f"  already exists: {exists}")

    if exists:
        asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    else:
        factory = unreal.DataAssetFactory()
        asset = asset_tools.create_asset(asset_name, "/Game/Weapons", unreal.WormWeaponDefinition, factory)

    if not asset:
        log(f"  ERROR: Failed to create {asset_path}")
        return None

    log(f"  asset: {asset}")

    # Set display name
    asset.set_editor_property("display_name", unreal.Text(display_name=display_name))

    # Set projectile class
    projectile_class = unreal.load_class(None, projectile_class_path)
    if projectile_class:
        asset.set_editor_property("projectile_class", projectile_class)

    # Set wind influence
    asset.set_editor_property("wind_influence", wind_influence)

    # Payloads cannot be set from Python (FInstancedStruct has no init API)
    # Log which payload type this weapon should have (to be set in editor)
    log(f"  payload type (set in editor): {payload_type}")

    # Save the asset
    saved = unreal.EditorAssetLibrary.save_loaded_asset(asset)
    log(f"  saved: {saved}")

    return asset

def main():
    """Create 7 weapon DataAssets for P2-3."""
    weapons = [
        ("DA_Weapon_Rocket", "Rocket Launcher", "crater", 1.0),
        ("DA_Weapon_Grenade", "Grenade", "crater", 1.0),
        ("DA_Weapon_Bouncer", "Bouncer", "knockback", 0.5),
        ("DA_Weapon_Mine", "Proximity Mine", "knockback", 0.0),
        ("DA_Weapon_ClusterBomb", "Cluster Bomb", "cluster", 1.0),
        ("DA_Weapon_Frag", "Frag Grenade", "cluster", 1.0),
        ("DA_Weapon_Flame", "Flame Thrower", "status", 0.3),
    ]

    results = []
    for asset_name, display_name, payload_type, wind in weapons:
        asset = create_weapon_da(asset_name, display_name, payload_type, wind_influence=wind)
        results.append(asset is not None)

    log(f"Created {sum(results)}/{len(weapons)} weapon DataAssets")

    with open(REPORT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))

if __name__ == "__main__":
    main()