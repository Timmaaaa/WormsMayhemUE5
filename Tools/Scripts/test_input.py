import unreal

unreal.log("=== START ===")
unreal.log("Python module: " + str(unreal))

# Test: InputAction_Factory verfügbar?
try:
    factory = unreal.InputAction_Factory()
    unreal.log("InputAction_Factory: OK")
except Exception as e:
    unreal.log_error(f"InputAction_Factory FAILED: {e}")

# Test: EAL verfügbar?
try:
    eal = unreal.EditorAssetLibrary
    unreal.log("EditorAssetLibrary: OK")
except Exception as e:
    unreal.log_error(f"EditorAssetLibrary FAILED: {e}")

unreal.log("=== END ===")