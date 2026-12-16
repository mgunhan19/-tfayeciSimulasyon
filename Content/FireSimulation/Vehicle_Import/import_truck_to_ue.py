import unreal

fbx_path = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Vehicle_Import\SM_FireTruck_Combined.fbx"
destination_path = "/Game/FireSimulation/Vehicle"

task = unreal.AssetImportTask()
task.filename = fbx_path
task.destination_path = destination_path
task.destination_name = "SM_FireTruck"
task.replace_existing = True
task.automated = True
task.save = True

# Static Mesh Import Options
options = unreal.FbxImportUI()
options.import_mesh = True
options.import_textures = True
options.import_materials = True
options.import_as_skeletal = False
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.generate_lightmap_u_vs = True
options.static_mesh_import_data.auto_generate_collision = True

task.options = options

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
asset_tools.import_asset_tasks([task])

truck_mesh = unreal.load_object(None, "/Game/FireSimulation/Vehicle/SM_FireTruck.SM_FireTruck")
if truck_mesh:
    bounds = truck_mesh.get_bounds()
    unreal.log_warning(f"RE-IMPORTED SM_FireTruck SUCCESSFULLY! Origin: {bounds.origin}, Box Extent: {bounds.box_extent}")
    unreal.EditorAssetLibrary.save_loaded_asset(truck_mesh)
else:
    unreal.log_error("Failed to load re-imported SM_FireTruck!")

