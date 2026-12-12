import unreal
import os

CONTENT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Content")
INPUT_DIR = os.path.join(CONTENT_DIR, "Input")
INPUT_PATH = "/Game/Input"
EAL = unreal.EditorAssetLibrary

unreal.log("=== START IMC FIX ===")

# Lade alle InputActions
ia_move = EAL.load_asset(f"{INPUT_PATH}/IA_Move")
ia_look = EAL.load_asset(f"{INPUT_PATH}/IA_Look")
ia_jump = EAL.load_asset(f"{INPUT_PATH}/IA_Jump")
ia_toggle_aim = EAL.load_asset(f"{INPUT_PATH}/IA_ToggleAim")
ia_fire_rope = EAL.load_asset(f"{INPUT_PATH}/IA_FireRope")
ia_rope_length = EAL.load_asset(f"{INPUT_PATH}/IA_RopeLength")
ia_jetpack = EAL.load_asset(f"{INPUT_PATH}/IA_Jetpack")
ia_parachute = EAL.load_asset(f"{INPUT_PATH}/IA_Parachute")
ia_cycle_weapon = EAL.load_asset(f"{INPUT_PATH}/IA_CycleWeapon")
ia_charge_fire = EAL.load_asset(f"{INPUT_PATH}/IA_ChargeFire")
ia_detach_rope = EAL.load_asset(f"{INPUT_PATH}/IA_DetachRope")
ia_skip_turn = EAL.load_asset(f"{INPUT_PATH}/IA_SkipTurn")

unreal.log("Loaded all InputActions")

# Helper-Funktion für Key
def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k

# Helper-Funktion für Negate
def make_negate():
    return unreal.InputModifierNegate()

# IMC_WormDefault
path = f"{INPUT_PATH}/IMC_WormDefault"
imc = EAL.load_asset(path)
if not imc:
    unreal.log_error("IMC_WormDefault nicht gefunden!")
else:
    unreal.log("Loading IMC_WormDefault")
    imc.unmap_all()
    
    # WASD ohne Swizzle — Enhanced Input liefert bereits korrekte Achsen
    imc.map_key(ia_move, make_key("W"))  # Vorwärts (Y+)
    mapping = imc.map_key(ia_move, make_key("S"))
    mapping.set_editor_property("modifiers", [make_negate()])  # Rückwärts (Y-)
    imc.map_key(ia_move, make_key("D"))  # Rechts (X+)
    mapping = imc.map_key(ia_move, make_key("A"))
    mapping.set_editor_property("modifiers", [make_negate()])  # Links (X-)
    
    imc.map_key(ia_look, make_key("Mouse2D"))
    imc.map_key(ia_rope_length, make_key("MouseWheelAxis"))
    
    # Andere Keys
    imc.map_key(ia_jump, make_key("SpaceBar"))
    imc.map_key(ia_toggle_aim, make_key("RightMouseButton"))
    imc.map_key(ia_charge_fire, make_key("LeftMouseButton"))
    imc.map_key(ia_fire_rope, make_key("E"))
    imc.map_key(ia_detach_rope, make_key("E"))
    imc.map_key(ia_jetpack, make_key("Q"))
    imc.map_key(ia_parachute, make_key("F"))
    imc.map_key(ia_cycle_weapon, make_key("Tab"))
    imc.map_key(ia_skip_turn, make_key("X"))
    
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("IMC_WormDefault fixed and saved")

# IMC_WormAim
path = f"{INPUT_PATH}/IMC_WormAim"
imc = EAL.load_asset(path)
if not imc:
    unreal.log_error("IMC_WormAim nicht gefunden!")
else:
    unreal.log("Loading IMC_WormAim")
    imc.unmap_all()
    
    # WASD auch im Aim-Kontext
    imc.map_key(ia_move, make_key("W"))
    mapping = imc.map_key(ia_move, make_key("S"))
    mapping.set_editor_property("modifiers", [make_negate()])
    imc.map_key(ia_move, make_key("D"))
    mapping = imc.map_key(ia_move, make_key("A"))
    mapping.set_editor_property("modifiers", [make_negate()])
    
    imc.map_key(ia_look, make_key("Mouse2D"))
    imc.map_key(ia_toggle_aim, make_key("RightMouseButton"))
    imc.map_key(ia_charge_fire, make_key("LeftMouseButton"))
    imc.map_key(ia_cycle_weapon, make_key("Tab"))
    
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("IMC_WormAim fixed and saved")

# IMC_WormNinjaRope
path = f"{INPUT_PATH}/IMC_WormNinjaRope"
imc = EAL.load_asset(path)
if not imc:
    unreal.log_error("IMC_WormNinjaRope nicht gefunden!")
else:
    unreal.log("Loading IMC_WormNinjaRope")
    imc.unmap_all()
    
    imc.map_key(ia_rope_length, make_key("MouseWheelAxis"))
    imc.map_key(ia_fire_rope, make_key("E"))
    imc.map_key(ia_detach_rope, make_key("E"))
    
    EAL.save_asset(path, only_if_is_dirty=False)
    unreal.log("IMC_WormNinjaRope fixed and saved")

unreal.log("=== IMC FIX DONE ===")