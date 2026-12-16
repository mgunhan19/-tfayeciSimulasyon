import bpy
import mathutils
import math

print("Starting export of Desktop/Gercekci_itfaye.blend...")

# Deselect all
bpy.ops.object.select_all(action='DESELECT')

# Find collection 'Itfaiye_Arabasi'
coll = bpy.data.collections.get('Itfaiye_Arabasi')
if not coll:
    print("ERROR: Collection Itfaiye_Arabasi not found!")
    exit(1)

# Convert all FONT/CURVE objects in collection to MESH
for obj in coll.objects:
    if obj.type == 'FONT':
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.convert(target='MESH')
        obj.select_set(False)

# Collect all mesh objects in Itfaiye_Arabasi
mesh_objs = [obj for obj in coll.objects if obj.type == 'MESH']
print(f"Found {len(mesh_objs)} mesh objects in Itfaiye_Arabasi")

# Duplicate them
bpy.ops.object.select_all(action='DESELECT')
for obj in mesh_objs:
    obj.select_set(True)

bpy.ops.object.duplicate()
duplicated = bpy.context.selected_objects

# Join them into a single mesh
bpy.context.view_layer.objects.active = duplicated[0]
bpy.ops.object.join()
joined_truck = bpy.context.active_object
joined_truck.name = "SM_FireTruck_Combined"

# Calculate bounding box to place origin at center-bottom of wheels
all_corners = [joined_truck.matrix_world @ mathutils.Vector(corner) for corner in joined_truck.bound_box]
min_x = min(c.x for c in all_corners)
max_x = max(c.x for c in all_corners)
min_y = min(c.y for c in all_corners)
max_y = max(c.y for c in all_corners)
min_z = min(c.z for c in all_corners)

center_x = (min_x + max_x) * 0.5
center_y = (min_y + max_y) * 0.5

print(f"Original Bounding Box: X=[{min_x:.3f}, {max_x:.3f}], Y=[{min_y:.3f}, {max_y:.3f}], Z=[{min_z:.3f}]")

# Set origin to (center_x, center_y, min_z)
bpy.context.scene.cursor.location = (center_x, center_y, min_z)
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
joined_truck.location = (0, 0, 0)
bpy.ops.object.transform_apply(location=True, rotation=False, scale=False)

# Rotate +90 degrees around Z so front (-Y) points along +X (Unreal Engine Forward)
joined_truck.rotation_euler = (0, 0, math.radians(90.0))
bpy.ops.object.transform_apply(location=False, rotation=True, scale=False)

fbx_path = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Vehicle_Import\SM_FireTruck_Combined.fbx"
bpy.ops.export_scene.fbx(
    filepath=fbx_path,
    use_selection=True,
    global_scale=1.0, # 1.0 because apply_unit_scale already converts Blender meters to UE centimeters
    apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_ALL',
    axis_forward='X',
    axis_up='Z',
    bake_space_transform=True,
    object_types={'MESH'},
    mesh_smooth_type='FACE'
)
print(f"SUCCESSFULLY EXPORTED FBX TO: {fbx_path}")
