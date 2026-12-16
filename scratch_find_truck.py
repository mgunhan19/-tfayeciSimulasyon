import unreal

world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/ThirdPerson/Lvl_ThirdPerson")
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
all_actors = subsystem.get_all_level_actors()

unreal.log_warning(f"=== SEARCHING ACTORS IN LEVEL (Total {len(all_actors)}) ===")
for a in all_actors:
    lbl = a.get_actor_label()
    cls_name = a.get_class().get_name()
    if any(k in lbl.lower() or k in cls_name.lower() for k in ["gercekci", "itfaye", "itfaiye", "truck"]):
        loc = a.get_actor_location()
        unreal.log_warning(f"FOUND MATCH: Label='{lbl}', Class='{cls_name}', Loc={loc}")
        # If static mesh actor, check mesh
        if hasattr(a, "static_mesh_component") and a.static_mesh_component:
            sm = a.static_mesh_component.static_mesh
            unreal.log_warning(f"   Mesh: {sm.get_path_name() if sm else 'None'}")

# Also search all asset registry for Gercekci
registry = unreal.AssetRegistryHelpers.get_asset_registry()
all_assets = registry.get_all_assets()
unreal.log_warning("=== SEARCHING ASSETS IN ASSET REGISTRY ===")
for ast in all_assets:
    ast_name = str(ast.asset_name).lower()
    pkg_name = str(ast.package_name).lower()
    if "gercekci" in ast_name or "gercekci" in pkg_name or "itfaye" in ast_name or "itfaiye" in ast_name:
        unreal.log_warning(f"Asset: {ast.package_name} ({ast.asset_class_path.asset_name})")
