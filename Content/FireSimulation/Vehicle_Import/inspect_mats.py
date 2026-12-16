import bpy

print("=== MATERIALS ===")
for mat in bpy.data.materials:
    print(f"Material: {mat.name}")
    if mat.use_nodes and mat.node_tree:
        for node in mat.node_tree.nodes:
            if node.type == 'BSDF_PRINCIPLED':
                base_color = node.inputs['Base Color'].default_value[:]
                print(f"  Base Color: {base_color}")

# Calculate bounding box of the whole truck
min_coord = [float('inf')]*3
max_coord = [float('-inf')]*3

for obj in bpy.data.objects:
    if obj.type == 'MESH':
        for v in obj.bound_box:
            world_v = obj.matrix_world @ bpy.types.mathutils.Vector(v)
            for i in range(3):
                min_coord[i] = min(min_coord[i], world_v[i])
                max_coord[i] = max(max_coord[i], world_v[i])

size = [max_coord[i] - min_coord[i] for i in range(3)]
print(f"TRUCK BOUNDS: Min={min_coord}, Max={max_coord}")
print(f"TRUCK SIZE (Meters): X={size[0]:.2f}, Y={size[1]:.2f}, Z={size[2]:.2f}")
