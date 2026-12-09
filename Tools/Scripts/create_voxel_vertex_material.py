"""
Erzeugt M_VoxelTerrain: Unlit-Material mit VertexColor -> BaseColor + Emissive.
Damit die Insel-Schichtung (Grass/Dirt/Rock/Bedrock) in WormsMayhem.exe sichtbar ist.
Headless via UnrealEditor-Cmd.exe mit PythonScriptPlugin.
"""

import unreal
import os

CONTENT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content")


def create_voxel_vertex_material():
    """Erzeugt M_VoxelTerrain unter /Game/Materials/."""

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    output_path = "/Game/Materials"
    material_name = "M_VoxelTerrain"

    # Ensure output directory exists.
    mat_dir = os.path.join(CONTENT_DIR, "Materials")
    os.makedirs(mat_dir, exist_ok=True)

    # Create material via factory.
    factory = unreal.MaterialFactoryNew()
    material = asset_tools.create_asset(material_name, output_path, unreal.Material, factory)

    if not material:
        unreal.log_error("Failed to create M_VoxelTerrain")
        return None

    # Set material domain to Surface.
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_SURFACE)

    # Probe shading model enum values.
    sm = unreal.MaterialShadingModel
    vals = [v for v in dir(sm) if not v.startswith("_")]
    unreal.log(f"MaterialShadingModel values: {vals}")
    # Try to find unlit.
    for v in vals:
        if "UNLIT" in v.upper():
            material.set_editor_property("shading_model", getattr(sm, v))
            unreal.log(f"Set shading_model to {v}")
            break

    # Create VertexColor expression.
    vc_expr = unreal.MaterialEditingLibrary.create_material_expression(
        material, unreal.MaterialExpressionVertexColor, -300, 0
    )

    # Connect VertexColor.RGB -> BaseColor.
    ok_base = unreal.MaterialEditingLibrary.connect_material_property(
        vc_expr, "RGB", unreal.MaterialProperty.MP_BASE_COLOR
    )
    unreal.log(f"Connected VertexColor -> BaseColor: {ok_base}")

    # Connect VertexColor.RGB -> EmissiveColor (for unlit visibility).
    ok_emissive = unreal.MaterialEditingLibrary.connect_material_property(
        vc_expr, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR
    )
    unreal.log(f"Connected VertexColor -> EmissiveColor: {ok_emissive}")

    # Recompile.
    errors = unreal.MaterialEditingLibrary.recompile_material(material)
    if errors:
        unreal.log_warning(f"Material compile warnings/errors: {errors}")
    else:
        unreal.log("Material compiled successfully")

    # Save.
    unreal.EditorAssetLibrary.save_asset(f"{output_path}/{material_name}")
    unreal.log(f"Created and saved {material_name} at {output_path}/{material_name}")

    return material


if __name__ == "__main__":
    create_voxel_vertex_material()