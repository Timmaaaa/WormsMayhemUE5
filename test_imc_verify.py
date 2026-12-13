import unreal

EAL = unreal.EditorAssetLibrary
imc = EAL.load_asset('/Game/Input/IMC_WormDefault')
mappings = imc.get_editor_property('default_key_mappings').mappings

print('IMC_WormDefault first 4 mappings:')
for i in range(min(4, len(mappings))):
    m = mappings[i]
    mods = m.modifiers
    mod_count = len(mods) if mods else 0
    print(f'  [{i}] modifiers: {mod_count}')

aim_imc = EAL.load_asset('/Game/Input/IMC_WormAim')
aim_mappings = aim_imc.get_editor_property('default_key_mappings').mappings

print('\nIMC_WormAim first 4 mappings:')
for i in range(min(4, len(aim_mappings))):
    m = aim_mappings[i]
    mods = m.modifiers
    mod_count = len(mods) if mods else 0
    print(f'  [{i}] modifiers: {mod_count}')