import bpy
import mathutils

# Deselect all
bpy.ops.object.select_all(action='DESELECT')

# Select all mesh objects except 'Zemin'
truck_objects = []
for obj in bpy.data.objects:
    if obj.type == 'MESH' and obj.name != 'Zemin':
        obj.select_set(True)
        truck_objects.append(obj)
    else:
        obj.select_set(False)

print(f"Selected {len(truck_objects)} truck objects for export.")

# Calculate bounds of truck
min_coord = [float('inf')]*3
max_coord = [float('-inf')]*3

for obj in truck_objects:
    for v in obj.bound_box:
        world_v = obj.matrix_world @ mathutils.Vector(v)
        for i in range(3):
            min_coord[i] = min(min_coord[i], world_v[i])
            max_coord[i] = max(max_coord[i], world_v[i])

size = [max_coord[i] - min_coord[i] for i in range(3)]
print(f"TRUCK BOUNDS: Min={min_coord}, Max={max_coord}")
print(f"TRUCK SIZE (Meters): X={size[0]:.2f}, Y={size[1]:.2f}, Z={size[2]:.2f}")

# Export to FBX
# In Blender, length units are meters. UE is cm (1m = 100cm).
fbx_path = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Vehicle_Import\SM_FireTruck.fbx"
bpy.ops.export_scene.fbx(
    filepath=fbx_path,
    use_selection=True,
    global_scale=1.0,
    apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_ALL',
    axis_forward='-Z',
    axis_up='Y',
    bake_space_transform=True,
    object_types={'MESH'},
    mesh_smooth_type='FACE'
)
print(f"Exported FBX successfully to {fbx_path}")
