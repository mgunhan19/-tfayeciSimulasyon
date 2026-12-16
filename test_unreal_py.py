import unreal

print("=== UNREAL PYTHON TEST ===")
print("Engine version:", unreal.SystemLibrary.get_engine_version())
print("Current level:", unreal.EditorLevelLibrary.get_editor_world().get_name())
