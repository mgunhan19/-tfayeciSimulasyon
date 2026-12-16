import unreal

mesh_path = "/Game/FireSimulation/Vehicle/SM_FireTruck.SM_FireTruck"
truck_mesh = unreal.load_object(None, mesh_path)

if truck_mesh:
    unreal.log_warning(f"=== TRUCK MESH FOUND: {truck_mesh.get_name()} ===")
    bounds = truck_mesh.get_bounds()
    unreal.log_warning(f"Origin: {bounds.origin}, Box Extent: {bounds.box_extent}, Sphere Radius: {bounds.sphere_radius}")
    
    # Check materials
    mats = truck_mesh.get_editor_property("static_materials")
    unreal.log_warning(f"Material count: {len(mats)}")
    for i, m in enumerate(mats):
        mat_interface = m.get_editor_property("material_interface")
        mat_name = mat_interface.get_name() if mat_interface else "None"
        slot_name = m.get_editor_property("material_slot_name")
        unreal.log_warning(f"  Slot {i}: '{slot_name}' -> {mat_name}")
else:
    unreal.log_error("SM_FireTruck not found!")
