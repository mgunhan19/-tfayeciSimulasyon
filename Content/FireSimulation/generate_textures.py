import os
import zlib
import struct
import math

textures_dir = r"c:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Textures"
models_dir = r"c:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Models"
os.makedirs(textures_dir, exist_ok=True)
os.makedirs(models_dir, exist_ok=True)

def write_png(filename, width, height, rgb_func):
    raw_data = bytearray()
    for y in range(height):
        raw_data.append(0)  # filter type 0 (None)
        for x in range(width):
            r, g, b = rgb_func(x, y, width, height)
            raw_data.extend([int(r) & 0xFF, int(g) & 0xFF, int(b) & 0xFF])
            
    compressed = zlib.compress(bytes(raw_data), 9)
    
    with open(filename, "wb") as f:
        # PNG Signature
        f.write(b'\x89PNG\r\n\x1a\n')
        
        # IHDR chunk
        ihdr_data = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
        f.write(struct.pack(">I", len(ihdr_data)))
        f.write(b'IHDR')
        f.write(ihdr_data)
        f.write(struct.pack(">I", zlib.crc32(b'IHDR' + ihdr_data)))
        
        # IDAT chunk
        f.write(struct.pack(">I", len(compressed)))
        f.write(b'IDAT')
        f.write(compressed)
        f.write(struct.pack(">I", zlib.crc32(b'IDAT' + compressed)))
        
        # IEND chunk
        f.write(struct.pack(">I", 0))
        f.write(b'IEND')
        f.write(struct.pack(">I", zlib.crc32(b'IEND')))

print("PBR Dokuları üretiliyor...")

# 1. T_Extinguisher_BaseColor (Kırmızı itfaiye gövdesi, siyah talimat bandı, sarı ikaz)
def ext_basecolor(x, y, w, h):
    # Orta kısımda siyah bilgi etiketi
    if 0.35 * h <= y <= 0.65 * h:
        # Etiket içi beyaz/sarı teknik çizgiler
        if (y % 16 < 3 and 0.1 * w <= x <= 0.9 * w) or (0.45 * h <= y <= 0.48 * h):
            return (240, 220, 50) # Sarı talimat şeridi
        return (25, 25, 28) # Siyah etiket zemin
    # Üst boyun ve kulp için metalik bölge
    elif y < 0.15 * h:
        return (45, 48, 52) # Koyu çelik
    else:
        # Gerçekçi toz kırmızı itfaiye boyası
        noise = (x * 7 + y * 13) % 15
        return (210 + noise, 25, 22)

write_png(os.path.join(textures_dir, "T_Extinguisher_BaseColor.png"), 256, 256, ext_basecolor)

# 2. T_Extinguisher_Normal (Normal Map - Mavi/Mor zemin, kabartmalı etiket kenarları)
def ext_normal(x, y, w, h):
    nx = 128
    ny = 128
    if abs(y - 0.35 * h) < 3 or abs(y - 0.65 * h) < 3:
        ny = 180 if y < 0.5 * h else 80
    if abs(x - 0.5 * w) < 2:
        nx = 170 # Dikiş çizgisi kabartması
    return (nx, ny, 255)

write_png(os.path.join(textures_dir, "T_Extinguisher_Normal.png"), 256, 256, ext_normal)

# 3. T_CharredWood_BaseColor (Kömürleşmiş Yanık Ahşap)
def charred_basecolor(x, y, w, h):
    grain = math.sin(x * 0.2) * math.cos(y * 0.05)
    noise = (x * 19 + y * 23) % 20
    is_ember = (math.sin(x * 0.15 + y * 0.1) > 0.85)
    if is_ember:
        return (255, 90, 10) # Kor alev çatlağı
    v = int(25 + 15 * grain + noise)
    return (v, int(v * 0.9), int(v * 0.8))

write_png(os.path.join(textures_dir, "T_CharredWood_BaseColor.png"), 256, 256, charred_basecolor)

# 4. T_CharredWood_Emissive (Akkor / Kor alev parıltı haritası)
def charred_emissive(x, y, w, h):
    is_ember = (math.sin(x * 0.15 + y * 0.1) > 0.85)
    if is_ember:
        return (255, 120, 20)
    return (0, 0, 0)

write_png(os.path.join(textures_dir, "T_CharredWood_Emissive.png"), 256, 256, charred_emissive)

print("Tüm PBR dokuları PNG olarak üretildi!")
