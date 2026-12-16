import bpy
import mathutils

# Deselect all
bpy.ops.object.select_all(action='DESELECT')

# Select all mesh objects except 'Zemin'
truck_meshes = [obj for obj in bpy.data.objects if obj.type == 'MESH' and obj.name != 'Zemin']

# Duplicate them so we don't mess up original
bpy.ops.object.select_all(action='DESELECT')
for obj in truck_meshes:
    obj.select_set(True)

bpy.ops.object.duplicate()
duplicated = bpy.context.selected_objects

# Set active object
bpy.context.view_layer.objects.active = duplicated[0]
bpy.ops.object.join()
joined_truck = bpy.context.active_object
joined_truck.name = "SM_FireTruck_Combined"

# Center the origin at bottom center of wheels
# Find bottom Z and center X, Y
min_z = min((joined_truck.matrix_world @ mathutils.Vector(v)).z for v in joined_truck.bound_box)
center_x = sum((joined_truck.matrix_world @ mathutils.Vector(v)).x for v in joined_truck.bound_box) / 8.0
center_y = sum((joined_truck.matrix_world @ mathutils.Vector(v)).y for v in joined_truck.bound_box) / 8.0

bpy.context.scene.cursor.location = (center_x, center_y, min_z)
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
joined_truck.location = (0, 0, 0)

# In Blender Y is forward or X is forward?
# Let's check: Y is usually length (9.65m), so Y is longitudinal axis!
# In Unreal Engine, +X is Forward, +Y is Right, +Z is Up.
# If Y is longitudinal in Blender, rotating 90 deg around Z aligns +Y with +X (or +X with forward).
# Let's rotate -90 deg around Z so length is along X!
joined_truck.rotation_euler = (0, 0, -1.5707963) # -90 deg
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

fbx_path = r"C:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Vehicle_Import\SM_FireTruck_Combined.fbx"
bpy.ops.export_scene.fbx(
    filepath=fbx_path,
    use_selection=True,
    global_scale=100.0, # Blender meters -> UE centimeters
    apply_unit_scale=True,
    apply_scale_options='FBX_SCALE_ALL',
    axis_forward='X',
    axis_up='Z',
    bake_space_transform=True,
    object_types={'MESH'},
    mesh_smooth_type='FACE'
)
print(f"Exported combined truck FBX to {fbx_path}")
