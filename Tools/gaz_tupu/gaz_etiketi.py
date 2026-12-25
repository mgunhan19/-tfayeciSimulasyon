"""Gaz tupu dokusu: 2048x2048. Yatay = tupun cevresi (77,7 cm), dikey = yukseklik 0-105 cm.
RGB boya ve etiket, alfa puruzluluk."""
import glob
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

W = H = 2048
PX, PZ = W / 77.7, H / 105.0          # piksel / cm
FONT = (glob.glob("/usr/share/fonts/**/Inter-Black.otf", recursive=True)
        or glob.glob("/usr/share/fonts/**/DejaVuSans-Bold.ttf", recursive=True))[0]
rng = np.random.default_rng(7)

def noise(cell):
    g = rng.random((max(2, H // cell), max(2, W // cell))).astype(np.float32)
    g[:, -1] = g[:, 0]
    return cv2.resize(g, (W, H), interpolation=cv2.INTER_CUBIC)

paint = Image.new("RGB", (W, H), (150, 16, 14))
d = ImageDraw.Draw(paint)
Z = lambda z: H - z * PZ
d.rectangle((0, 0, W, Z(88)), fill=(196, 150, 20))        # omuz: sari
d.rectangle((0, Z(88), W, Z(85.5)), fill=(225, 225, 220)) # beyaz bant

def text(img, cx, cz, s, cm, fill):
    """Yatay ve dikey piksel yogunlugu farkli; yazi once kare cizilip esnetilir."""
    f = ImageFont.truetype(FONT, 200)
    l, t, r, b = f.getbbox(s)
    m = Image.new("L", (r - l + 8, b - t + 8), 0)
    ImageDraw.Draw(m).text((4 - l, 4 - t), s, font=f, fill=255)
    h = cm * PZ; w = m.width / m.height * cm * PX
    m = m.resize((int(w), int(h)), Image.LANCZOS)
    img.paste(Image.new("RGB", m.size, fill), (int(cx - w / 2), int(Z(cz) - h / 2)), m)

label = np.zeros((H, W), np.float32)
for cx in (W * 0.25, W * 0.75):
    x0, x1 = cx - 12.5 * PX, cx + 12.5 * PX
    box = (x0, Z(76), x1, Z(37))
    d.rounded_rectangle(box, radius=18, fill=(228, 226, 216))
    cv2.rectangle(label, (int(box[0]), int(box[1])), (int(box[2]), int(box[3])), 1.0, -1)
    d.rectangle((x0, Z(74.5), x1, Z(68)), fill=(24, 24, 26))
    text(paint, cx, 71.2, "YANICI GAZ", 3.2, (240, 238, 228))
    c = Z(57)
    dia = lambda r: [(cx, c - r * PZ), (cx + r * PX, c), (cx, c + r * PZ), (cx - r * PX, c)]
    d.polygon(dia(9.6), fill=(200, 24, 22)); d.polygon(dia(8.3), fill=(236, 234, 226))
    t = np.linspace(0, 1, 9)
    flame = [(0, 5.4), (1.0, 3.2), (2.3, 1.9), (1.9, 0.6), (3.0, 1.0), (2.9, -1.6), (1.5, -3.2),
             (-1.5, -3.2), (-2.9, -1.4), (-2.6, 0.9), (-1.5, 0.2), (-1.4, 2.6)]
    d.polygon([(cx + a * PX, c - b * PZ) for a, b in flame], fill=(24, 24, 26))
    d.polygon([(cx + a * PX, c - b * PZ) for a, b in [(0.2, 0.4), (1.2, -1.4), (0.7, -2.7), (-0.7, -2.7), (-1.2, -1.3)]], fill=(236, 234, 226))
    d.rectangle((cx - 3 * PX, Z(57 - 4.0), cx + 3 * PX, Z(57 - 4.7)), fill=(24, 24, 26))
    text(paint, cx, 44.4, "ATEŞTEN UZAK TUT", 1.7, (24, 24, 26))
    text(paint, cx, 40.6, "50 L   200 BAR", 1.5, (24, 24, 26))

img = np.asarray(paint, np.float32) / 255
grime = np.clip(noise(256) * .5 + noise(64) * .3 + noise(16) * .2, 0, 1)
low = np.clip((np.arange(H) - Z(16)) / (H - Z(16)), 0, 1)[:, None]      # dipte kir
dark = np.clip((grime - .55) * 1.1, 0, .35) + low * grime * .55
img *= (1 - dark)[..., None]
# Boya dokulmeleri: ince dikey cizikler ve noktalar, altinda gri metal
chip = np.zeros((H, W), np.uint8)
for _ in range(260):
    x, y = int(rng.integers(0, W)), int(rng.integers(0, H)); n = int(rng.integers(6, 60))
    cv2.line(chip, (x, y), (x + int(rng.integers(-6, 7)), y + n), 255, int(rng.integers(1, 3)), cv2.LINE_AA)
for _ in range(500):
    p = rng.random()
    y = int(H - rng.random() ** 3 * H * .4) if p < .7 else int(rng.integers(0, H))
    cv2.circle(chip, (int(rng.integers(0, W)), min(y, H - 1)), int(rng.integers(1, 6)), 255, -1, cv2.LINE_AA)
a = (chip / 255.0 * (noise(32) > .35))[..., None]
img = img * (1 - a) + np.array([.24, .22, .21]) * a
rough = np.clip(.38 + .30 * label + .25 * dark + .2 * a[..., 0] + (noise(8) - .5) * .08, .2, .95)
out = np.dstack([img, rough])
Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8), "RGBA").save("T_GazTupu.png")
