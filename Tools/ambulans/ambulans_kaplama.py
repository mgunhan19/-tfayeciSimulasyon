"""112 ambulans kaplamasi: yan (iki yuz) ve arka/on resimleri. Olculer gercek cm."""
from PIL import Image, ImageDraw, ImageFont
B = "/usr/share/fonts/opentype/inter/Inter-Black.otf"
S = 4  # piksel / cm
WHITE, RED, BLUE, LIME = (240, 241, 243), (196, 12, 24), (14, 58, 150), (214, 232, 40)

def text(d, xy, t, h, fill, anchor="mm"):
    f = ImageFont.truetype(B, 100)
    b = f.getbbox("H")
    d.text(xy, t, font=ImageFont.truetype(B, int(100 * h / (b[3] - b[1]))), fill=fill, anchor=anchor)

def cross(d, cx, cy, r):
    w = r * 0.34
    for box in ((cx - r, cy - w, cx + r, cy + w), (cx - w, cy - r, cx + w, cy + r)):
        d.rounded_rectangle(box, radius=w * 0.25, fill=BLUE)
    p = [(-.86, 0), (-.4, 0), (-.22, -.42), (.02, .5), (.2, -.16), (.32, 0), (.86, 0)]
    d.line([(cx + a * r, cy + b * r) for a, b in p], fill=WHITE, width=int(r * 0.11), joint="curve")

W, H = 700, 307
def side(front_right):
    im = Image.new("RGB", (W * S, H * S), WHITE); d = ImageDraw.Draw(im)
    X = (lambda a: a * S) if front_right else (lambda a: (W - a) * S)
    Z = lambda z: (H - z) * S
    def rect(a, b, z0, z1, c):
        x = sorted((X(a), X(b))); d.rectangle((x[0], Z(z1), x[1], Z(z0)), fill=c)
    rect(0, 700, 92, 130, RED); rect(0, 700, 84, 89, LIME); rect(0, 700, 133, 138, BLUE)
    text(d, (X(262), Z(227)), "AMBULANS", 24 * S, RED)
    text(d, (X(262), Z(111)), "ACİL SAĞLIK HİZMETİ", 17 * S, WHITE)
    cross(d, X(112), Z(178), 25 * S)
    text(d, (X(275), Z(178)), "112", 44 * S, RED)
    text(d, (X(415), Z(178)), "ACİL", 20 * S, BLUE)
    text(d, (X(545), Z(66)), "112", 13 * S, RED)
    return im.resize((2048, 1024), Image.LANCZOS)

atlas = Image.new("RGB", (2048, 2048))
atlas.paste(side(True), (0, 0)); atlas.paste(side(False), (0, 1024))
atlas.save("T_Ambulans_Yan.png")

w = 220
def end(rear):
    im = Image.new("RGB", (w * S, H * S), WHITE); d = ImageDraw.Draw(im); Z = lambda z: (H - z) * S; c = w * S // 2
    if rear:
        # geri gorus icin egik seritler: sol ve sag yarida ortaya dogru yukselir
        bh = int(45 * S)
        half = Image.new("RGB", (c, bh), LIME); hd = ImageDraw.Draw(half)
        for k in range(-3, 8):
            x0 = k * 44 * S
            hd.polygon([(x0, bh), (x0 + 22 * S, bh), (x0 + 67 * S, 0), (x0 + 45 * S, 0)], fill=RED)
        im.paste(half, (0, int(Z(90)))); im.paste(half.transpose(Image.FLIP_LEFT_RIGHT), (c, int(Z(90))))
        d.rectangle((0, Z(130), w * S, Z(92)), fill=RED); d.rectangle((0, Z(138), w * S, Z(133)), fill=BLUE)
        text(d, (c, Z(228)), "AMBULANS", 21 * S, RED)
        text(d, (c - 48 * S, Z(178)), "112", 30 * S, RED); cross(d, c + 48 * S, Z(178), 22 * S)
    else:
        text(d, (c, Z(228)), "AMBULANS", 17 * S, RED)
        t = Image.new("RGB", (150 * S, 20 * S), WHITE); td = ImageDraw.Draw(t)
        text(td, (75 * S, 10 * S), "AMBULANS", 13 * S, RED)
        im.paste(t.transpose(Image.FLIP_LEFT_RIGHT), (c - 75 * S, int(Z(133))))
    return im.resize((1024, 1024), Image.LANCZOS)
o = Image.new("RGB", (2048, 1024)); o.paste(end(True), (0, 0)); o.paste(end(False), (1024, 0)); o.save("T_Ambulans_ArkaOn.png")
