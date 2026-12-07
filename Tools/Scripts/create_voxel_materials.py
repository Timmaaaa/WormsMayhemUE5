"""
Erzeugt Voxel-Material-Assets für WormsMayhemUE5.
Headless via UnrealEditor-Cmd.exe mit PythonScriptPlugin.
"""

import unreal
import os

def create_voxel_materials():
    """Erzeugt DA_Mat_Grass, DA_Mat_Dirt, DA_Mat_Rock und DA_Mat_Bedrock."""
    
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    
    # Output-Pfad: Plugins/WormsBaseGame/Content/VoxelMaterials/
    output_path = "/WormsBaseGame/VoxelMaterials"
    
    # Material-Definitionen: (Name, MaterialId, BlastResistance, Restitution, bAllowRopeAttach, SurfaceColor)
    materials = [
        ("DA_Mat_Grass", 1, 0.2, 0.3, True, unreal.Color(110, 110, 90, 255)),
        ("DA_Mat_Dirt", 2, 0.5, 0.2, True, unreal.Color(139, 90, 43, 255)),
        ("DA_Mat_Rock", 3, 0.8, 0.1, True, unreal.Color(128, 128, 128, 255)),
        ("DA_Mat_Bedrock", 4, 100.0, 0.05, False, unreal.Color(64, 64, 64, 255)),
    ]
    
    created_assets = []
    
    for name, mat_id, blast_res, restitution, allow_rope, color in materials:
        # DataAsset erstellen.
        asset_data = unreal.VoxelMaterialAssetData()
        
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("new_object_type", unreal.VoxelMaterialAsset)
        
        asset = asset_tools.create_asset(name, output_path, unreal.VoxelMaterialAsset, factory)
        
        if asset:
            # Property-Werte setzen.
            asset.set_editor_property("MaterialId", mat_id)
            asset.set_editor_property("BlastResistance", blast_res)
            asset.set_editor_property("Restitution", restitution)
            asset.set_editor_property("bAllowRopeAttach", allow_rope)
            asset.set_editor_property("SurfaceColor", color)
            
            # Asset speichern.
            asset_tools.save_asset(asset.get_path_name())
            
            created_assets.append(name)
            unreal.log(f"Created {name} (MaterialId={mat_id})")
        else:
            unreal.log_error(f"Failed to create {name}")
    
    unreal.log(f"Created {len(created_assets)} voxel materials: {', '.join(created_assets)}")

if __name__ == "__main__":
    create_voxel_materials()