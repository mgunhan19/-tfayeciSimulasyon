import unreal

level_path = "/Game/ThirdPerson/Lvl_ThirdPerson"
print(f"Loading map: {level_path}")
world = unreal.EditorLoadingAndSavingUtils.load_map(level_path)
print(f"Loaded world: {world.get_name() if world else 'None'}")

if world:
    # Check actor count
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actors = actor_subsystem.get_all_level_actors()
    print(f"Total level actors: {len(actors)}")
    
    # Save level
    saved = unreal.EditorLoadingAndSavingUtils.save_current_level()
    print(f"Save current level result: {saved}")
