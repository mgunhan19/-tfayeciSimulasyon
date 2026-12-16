import os
import math

content_dir = r"c:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Models"
os.makedirs(content_dir, exist_ok=True)

def write_obj_cylinder(filename, radius_bottom, radius_top, height, segments=16, offset_z=0.0):
    vertices = []
    faces = []
    
    # Bottom center
    vertices.append((0, 0, offset_z))
    # Bottom ring
    for i in range(segments):
        angle = 2 * math.pi * i / segments
        x = radius_bottom * math.cos(angle)
        y = radius_bottom * math.sin(angle)
        vertices.append((x, y, offset_z))
        
    # Top ring
    top_start = len(vertices) + 1
    for i in range(segments):
        angle = 2 * math.pi * i / segments
        x = radius_top * math.cos(angle)
        y = radius_top * math.sin(angle)
        vertices.append((x, y, offset_z + height))
    # Top center
    vertices.append((0, 0, offset_z + height))
    top_center = len(vertices)

    # Faces
    # Bottom cap
    for i in range(1, segments + 1):
        next_i = 1 if i == segments else i + 1
        faces.append((1, next_i + 1, i + 1))
        
    # Sides
    for i in range(segments):
        b1 = 2 + i
        b2 = 2 + (i + 1) % segments
        t1 = top_start + i
        t2 = top_start + (i + 1) % segments
        faces.append((b1, b2, t2))
        faces.append((b1, t2, t1))
        
    # Top cap
    for i in range(segments):
        t1 = top_start + i
        t2 = top_start + (i + 1) % segments
        faces.append((top_center, t1, t2))

    return vertices, faces

def export_obj(path, objects):
    with open(path, "w", encoding="utf-8") as f:
        f.write("# Generated FireSimulation 3D Model\n")
        f.write("mtllib Materials.mtl\n\n")
        
        vertex_offset = 1
        for obj_name, mat_name, (verts, faces) in objects:
            f.write(f"o {obj_name}\n")
            f.write(f"usemtl {mat_name}\n")
            for v in verts:
                f.write(f"v {v[0]:.4f} {v[1]:.4f} {v[2]:.4f}\n")
            for face in faces:
                f_indices = [idx + vertex_offset - 1 for idx in face]
                f.write(f"f {' '.join(str(idx) for idx in f_indices)}\n")
            vertex_offset += len(verts)
            f.write("\n")

# 1. YANGIN TÜPÜ (SM_FireExtinguisher.obj)
fe_objects = []
# Gövde (Kırmızı Çelik Silindir)
v_body, f_body = write_obj_cylinder("", 12.0, 12.0, 50.0, 20, 0.0)
fe_objects.append(("Extinguisher_Tank", "M_FireRed", (v_body, f_body)))

# Üst Kubbe / Boyun (Siyah/Metalik)
v_neck, f_neck = write_obj_cylinder("", 12.0, 4.0, 6.0, 16, 50.0)
fe_objects.append(("Extinguisher_Neck", "M_DarkMetal", (v_neck, f_neck)))

# Vana ve Kulp Mekanizması
v_valve, f_valve = write_obj_cylinder("", 4.0, 3.5, 8.0, 12, 56.0)
fe_objects.append(("Extinguisher_Valve", "M_SteelChrome", (v_valve, f_valve)))

# Püskürtme Hortumu
v_hose, f_hose = write_obj_cylinder("", 2.2, 2.0, 35.0, 10, 25.0)
fe_objects.append(("Extinguisher_Hose", "M_RubberBlack", (v_hose, f_hose)))

export_obj(os.path.join(content_dir, "SM_FireExtinguisher.obj"), fe_objects)

# 2. YANGIN HİDRANTI (SM_FireHydrant.obj)
fh_objects = []
# Alt Taban Flanşı
v_base, f_base = write_obj_cylinder("", 28.0, 22.0, 12.0, 20, 0.0)
fh_objects.append(("Hydrant_Base", "M_DarkMetal", (v_base, f_base)))

# Ana Gövde Kolonu
v_pillar, f_pillar = write_obj_cylinder("", 18.0, 18.0, 65.0, 20, 12.0)
fh_objects.append(("Hydrant_Body", "M_FireRed", (v_pillar, f_pillar)))

# Üst Başlık Kubbesi
v_top, f_top = write_obj_cylinder("", 20.0, 6.0, 15.0, 16, 77.0)
fh_objects.append(("Hydrant_TopCap", "M_FireRed", (v_top, f_top)))

# Üst Açma Somunu
v_nut, f_nut = write_obj_cylinder("", 5.0, 5.0, 8.0, 6, 92.0)
fh_objects.append(("Hydrant_TopNut", "M_SteelChrome", (v_nut, f_nut)))

export_obj(os.path.join(content_dir, "SM_FireHydrant.obj"), fh_objects)

# 3. İTFAİYE BALTASI (SM_FireAxe.obj)
fa_objects = []
# Balta Sapı (Fiberglass/Ahşap Sarı/Kırmızı)
v_handle, f_handle = write_obj_cylinder("", 2.0, 2.2, 85.0, 10, 0.0)
fa_objects.append(("Axe_Handle", "M_HazardYellow", (v_handle, f_handle)))

# Balta Çelik Başı
v_head, f_head = write_obj_cylinder("", 6.0, 1.5, 18.0, 8, 80.0)
fa_objects.append(("Axe_Head", "M_SteelChrome", (v_head, f_head)))

export_obj(os.path.join(content_dir, "SM_FireAxe.obj"), fa_objects)

# 4. YANICI KİMYASAL VARİL (SM_HazardBarrel.obj)
hb_objects = []
# Alt Bölüm
v_b1, f_b1 = write_obj_cylinder("", 28.0, 30.0, 30.0, 20, 0.0)
hb_objects.append(("Barrel_Lower", "M_HazardYellow", (v_b1, f_b1)))
# Orta Kabartma
v_b2, f_b2 = write_obj_cylinder("", 30.0, 30.0, 30.0, 20, 30.0)
hb_objects.append(("Barrel_Middle", "M_DarkMetal", (v_b2, f_b2)))
# Üst Bölüm
v_b3, f_b3 = write_obj_cylinder("", 30.0, 28.0, 30.0, 20, 60.0)
hb_objects.append(("Barrel_Upper", "M_HazardYellow", (v_b3, f_b3)))

export_obj(os.path.join(content_dir, "SM_HazardBarrel.obj"), hb_objects)

# MATERYAL KÜTÜPHANESİ (.mtl)
with open(os.path.join(content_dir, "Materials.mtl"), "w", encoding="utf-8") as f:
    f.write("""
newmtl M_FireRed
Ka 0.2 0.02 0.02
Kd 0.85 0.08 0.08
Ks 0.5 0.5 0.5
Ns 32.0

newmtl M_SteelChrome
Ka 0.3 0.3 0.3
Kd 0.7 0.72 0.75
Ks 0.9 0.9 0.9
Ns 90.0

newmtl M_DarkMetal
Ka 0.1 0.1 0.1
Kd 0.2 0.2 0.22
Ks 0.4 0.4 0.4
Ns 20.0

newmtl M_RubberBlack
Ka 0.05 0.05 0.05
Kd 0.1 0.1 0.1
Ks 0.1 0.1 0.1
Ns 8.0

newmtl M_HazardYellow
Ka 0.2 0.18 0.02
Kd 0.95 0.8 0.05
Ks 0.3 0.3 0.3
Ns 25.0
""")

print("Tüm 3D modeller ve materyaller başarıyla oluşturuldu!")
