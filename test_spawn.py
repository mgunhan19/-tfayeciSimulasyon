import unreal

print("=== Testing Actor Spawning via Python ===")
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

world = unreal.EditorLevelLibrary.get_editor_world()
print("World:", world.get_name())

# Test loading mesh
cube_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
print("Cube mesh loaded:", cube_mesh is not None)

# Test spawning a StaticMeshActor
spawn_loc = unreal.Vector(0, 0, 500)
spawn_rot = unreal.Rotator(0, 0, 0)
actor = actor_subsystem.spawn_actor_from_class(unreal.StaticMeshActor, spawn_loc, spawn_rot)
if actor:
    actor.set_actor_label("Test_Python_Cube")
    actor.set_folder_path("House/Test")
    sm_comp = actor.static_mesh_component
    sm_comp.set_static_mesh(cube_mesh)
    sm_comp.set_collision_profile_name("BlockAll")
    print("Spawned test actor:", actor.get_actor_label(), "at", actor.get_actor_location())
    # Delete test actor so we don't leave junk
    actor_subsystem.destroy_actor(actor)
    print("Test actor cleaned up successfully")
