import bpy

print("=== BLENDER OBJECTS ===")
for obj in bpy.data.objects:
    print(f"Object: {obj.name}, Type: {obj.type}, Parent: {obj.parent.name if obj.parent else None}")
    for slot in obj.material_slots:
        if slot.material:
            print(f"  Material: {slot.material.name}")

print("=== MESHES ===")
for mesh in bpy.data.meshes:
    print(f"Mesh: {mesh.name}, Verts: {len(mesh.vertices)}, Polys: {len(mesh.polygons)}")
