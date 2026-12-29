"""
Genera los personajes de la novela visual: PNG transparentes de 460x640,
pensados para apoyarse en el borde inferior de la pantalla.

  aria.png       la aprendiz de farolera (character.png es una copia)
  guide.png      Musgo, el guardián del bosque
  villain.png    Umbra, la sombra de la cueva

Uso:  python make_sprites.py
"""

from PIL import Image, ImageChops, ImageDraw, ImageFilter
import math
import random

from art_common import (SS, ellipse_mask, hex_color, lerp, polygon_mask, save,
                        scale_mask, scaled, spline)

W, H = 460, 640
SIZE = (W * SS, H * SS)


class Figure:
    """Lienzo transparente donde cada forma puede llevar sombra y luz recortadas."""

    def __init__(self):
        self.img = Image.new("RGBA", SIZE, (0, 0, 0, 0))

    def paint(self, mask, color):
        layer = Image.new("RGBA", SIZE, color + (0,))
        layer.putalpha(mask)
        self.img = Image.alpha_composite(self.img, layer)

    def shape(self, mask, color, shade=None, shade_shift=(34, 0), light=None):
        """shade oscurece el lado izquierdo; light ilumina el derecho."""
        self.paint(mask, color)
        dx, dy = shade_shift[0] * SS, shade_shift[1] * SS
        if shade is not None:
            self.paint(ImageChops.subtract(mask, ImageChops.offset(mask, dx, dy)), shade)
        if light is not None:
            rim = ImageChops.subtract(mask, ImageChops.offset(mask, -5 * SS, 3 * SS))
            self.paint(scale_mask(rim, 0.8), light)

    def curve(self, points, color, **options):
        self.shape(polygon_mask(SIZE, spline(points)), color, **options)

    def oval(self, cx, cy, rx, ry, color, **options):
        self.shape(ellipse_mask(SIZE, cx, cy, rx, ry), color, **options)

    def stroke(self, points, width, color, closed=False):
        mask = Image.new("L", SIZE, 0)
        draw = ImageDraw.Draw(mask)
        line = spline(points, closed=closed, steps=90)
        for index, (x, y) in enumerate(line):
            r = (width(index / len(line)) if callable(width) else width) / 2
            draw.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], fill=255)
        self.paint(mask, color)

    def glow(self, cx, cy, radius, color, strength):
        mask = ellipse_mask(SIZE, cx, cy, radius * 0.5, radius * 0.5)
        mask = mask.filter(ImageFilter.GaussianBlur(radius * 0.24 * SS))
        self.paint(scale_mask(mask, strength), color)

    def clipped(self, mask, inner, color):
        self.paint(ImageChops.multiply(mask, inner), color)


C = hex_color
FLAME, FLAME_CORE = C("#F2A541"), C("#FFF0C2")


def make_aria():
    f = Figure()
    skin, skin_shade = C("#E9B48C"), C("#C98A6E")
    hair, hair_light = C("#3B2338"), C("#6B3F4C")
    poncho, poncho_shade, poncho_light = C("#B8433A"), C("#7F2C3B"), C("#EE8A55")

    # Pelo que cae por detrás.
    f.curve([(196, 74), (278, 92), (306, 180), (298, 282), (246, 312), (160, 312),
             (108, 280), (100, 178), (124, 98)], hair)

    # Cuello y poncho.
    f.curve([(178, 250), (228, 250), (234, 322), (172, 322)], skin_shade)
    body = [(204, 292), (262, 312), (326, 392), (362, 520), (374, 690),
            (38, 690), (50, 520), (84, 392), (146, 312)]
    body_mask = polygon_mask(SIZE, spline(body))
    f.shape(body_mask, poncho, shade=poncho_shade, shade_shift=(46, 0), light=poncho_light)

    # Guardas tejidas, recortadas al poncho.
    for y, height, tone in ((470, 9, "#F1D3A0"), (490, 26, "#5B2A4A"), (527, 9, "#F1D3A0")):
        top = [(x, y + 26 * math.sin(math.pi * (x / W))) for x in range(0, W + 1, 20)]
        band = top + [(x, yy + height) for x, yy in reversed(top)]
        f.clipped(body_mask, polygon_mask(SIZE, band), C(tone))
    for x in range(20, 420, 36):
        y = 503 + 26 * math.sin(math.pi * (x / W))
        f.clipped(body_mask, polygon_mask(SIZE, [(x, y - 9), (x + 11, y), (x, y + 9), (x - 11, y)]), C("#F2A541"))

    # Bufanda.
    f.curve([(140, 300), (204, 322), (268, 300), (280, 330), (206, 360), (128, 330)],
            C("#E9D7B4"), shade=C("#BFA58E"), shade_shift=(26, 0))

    # Cara y orejas.
    f.oval(131, 196, 13, 19, skin_shade)
    f.oval(277, 196, 13, 19, skin)
    f.curve([(204, 98), (262, 122), (276, 190), (256, 252), (204, 284), (152, 252),
             (132, 190), (146, 122)], skin, shade=skin_shade, shade_shift=(15, 0))
    for x in (164, 246):
        f.paint(scale_mask(ellipse_mask(SIZE, x, 224, 17, 11).filter(ImageFilter.GaussianBlur(4 * SS)), 0.65),
                C("#E0705A"))

    # Flequillo hacia un costado y brillo del pelo.
    f.curve([(204, 72), (270, 90), (296, 158), (290, 214), (274, 172), (240, 140),
             (196, 154), (150, 172), (130, 218), (114, 164), (138, 94)], hair)
    f.stroke([(158, 108), (200, 92), (246, 104)], lambda t: 8 * math.sin(math.pi * t) + 1, hair_light)

    # Ojos, cejas, nariz y boca.
    for x in (176, 236):
        f.oval(x, 200, 9.5, 13.5, C("#2A1A2E"))
        f.oval(x + 3, 195, 3.4, 4.2, (255, 250, 235))
        f.oval(x - 3, 206, 1.9, 2.2, C("#C98A6E"))
    f.stroke([(162, 176), (176, 170), (189, 174)], lambda t: 5 * math.sin(math.pi * t) + 1, hair)
    f.stroke([(223, 174), (236, 170), (250, 176)], lambda t: 5 * math.sin(math.pi * t) + 1, hair)
    f.stroke([(207, 214), (211, 226), (204, 228)], 2.6, skin_shade)
    f.stroke([(190, 246), (206, 254), (222, 246)], lambda t: 3.6 * math.sin(math.pi * t) + 1, C("#8A3B3F"))

    # Brazo que levanta el farol.
    f.curve([(306, 420), (352, 372), (378, 322), (400, 334), (394, 396), (352, 470), (318, 480)],
            poncho, shade=poncho_shade, shade_shift=(12, 0), light=poncho_light)
    f.glow(392, 362, 78, FLAME, 0.6)
    f.stroke([(372, 306), (378, 272), (406, 272), (412, 306)], 4, C("#4A3350"))
    f.curve([(376, 300), (392, 294), (408, 302), (404, 326), (384, 328)], skin)
    metal = C("#4A3350")
    f.shape(polygon_mask(SIZE, [(366, 332), (418, 332), (408, 314), (376, 314)]), metal)
    f.shape(polygon_mask(SIZE, [(370, 332), (414, 332), (420, 398), (364, 398)]), C("#F7C068"))
    f.curve([(392, 344), (402, 368), (400, 388), (384, 388), (381, 368)], C("#FFF0C2"))
    for x0, x1 in ((370, 364), (392, 392), (414, 420)):
        f.stroke([(x0, 332), (x1, 398)], 3.4, metal)
    f.shape(polygon_mask(SIZE, [(358, 398), (426, 398), (422, 411), (362, 411)]), metal)

    save(f.img, "aria.png")
    save(f.img, "character.png")


def make_guide():
    rnd = random.Random(3)
    f = Figure()
    moss, moss_shade, moss_light = C("#4F7A5A"), C("#2C4F4A"), C("#A9C77A")
    bark = C("#6B4A45")

    # Astas de rama con hojas.
    for side in (-1, 1):
        def at(dx, y):
            return (230 + side * dx, y)
        f.stroke([at(44, 190), at(84, 128), at(92, 70), at(128, 22)], lambda t: 17 * (1 - t) + 4, bark)
        f.stroke([at(80, 134), at(126, 116), at(158, 78)], lambda t: 11 * (1 - t) + 3, bark)
        f.stroke([at(91, 80), at(66, 48), at(64, 20)], lambda t: 9 * (1 - t) + 3, bark)
        for dx, y in ((128, 22), (158, 78), (64, 20), (112, 48), (140, 100)):
            f.curve([at(dx, y - 14), at(dx + 10, y), at(dx, y + 14), at(dx - 10, y)],
                    moss_light if side > 0 else C("#7FA468"))

    # Cuerpo: una loma de musgo.
    body = [(230, 150), (318, 178), (372, 270), (394, 400), (412, 540), (416, 690),
            (44, 690), (48, 540), (66, 400), (88, 270), (142, 178)]
    mask = polygon_mask(SIZE, spline(body))
    tufts = mask.copy()
    draw = ImageDraw.Draw(tufts)
    for x, y in spline(body, steps=9):
        r = rnd.uniform(8, 17)
        draw.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], fill=255)
    f.shape(tufts, moss, shade=moss_shade, shade_shift=(52, 0), light=moss_light)

    # Mechones de musgo sobre el cuerpo.
    for _ in range(95):
        x, y = rnd.uniform(60, 410), rnd.uniform(330, 640)
        r = rnd.uniform(7, 15)
        arc = Image.new("L", SIZE, 0)
        ImageDraw.Draw(arc).arc([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS],
                                20, 160, fill=150, width=int(2.6 * SS))
        f.clipped(tufts, arc, moss_light if x > 200 else C("#5F8C68"))

    # Máscara de madera.
    face = [(230, 176), (292, 200), (308, 262), (284, 330), (230, 366), (176, 330), (152, 262), (168, 200)]
    face_mask = polygon_mask(SIZE, spline(face))
    f.shape(face_mask, C("#E4CFA6"), shade=C("#B2946F"), shade_shift=(20, 0))
    for dx in (-34, -12, 14, 36):
        grain = Image.new("L", SIZE, 0)
        ImageDraw.Draw(grain).line(scaled(spline([(230 + dx, 180), (230 + dx * 0.8, 206), (230 + dx * 1.1, 226)],
                                                 closed=False)), fill=150, width=int(2.4 * SS))
        f.clipped(face_mask, grain, C("#B2946F"))
    for x in (200, 260):
        f.oval(x, 262, 19, 23, C("#33251F"))
        f.glow(x, 264, 34, FLAME, 0.7)
        f.oval(x, 264, 8, 10, C("#FFD98A"))
    f.stroke([(230, 278), (226, 304), (234, 306)], 4, C("#94755A"))
    f.stroke([(206, 330), (230, 337), (254, 330)], lambda t: 4.5 * math.sin(math.pi * t) + 1, C("#5B4037"))

    # Hongos en el hombro.
    for x, y, r in ((352, 262, 20), (380, 288, 14), (336, 244, 12)):
        f.curve([(x - r * 0.3, y), (x + r * 0.3, y), (x + r * 0.36, y + r * 1.3), (x - r * 0.36, y + r * 1.3)],
                C("#F1E2C4"))
        f.curve([(x, y - r * 0.9), (x + r, y - r * 0.05), (x + r * 0.7, y + r * 0.3), (x - r * 0.7, y + r * 0.3),
                 (x - r, y - r * 0.05)], C("#D9694A"))
        f.oval(x - r * 0.3, y - r * 0.3, r * 0.17, r * 0.15, C("#F9E7C8"))
        f.oval(x + r * 0.35, y - r * 0.12, r * 0.14, r * 0.12, C("#F9E7C8"))

    save(f.img, "guide.png")


def make_villain():
    rnd = random.Random(9)
    f = Figure()
    cloak, cloak_dark, rim = C("#2E2852"), C("#1A1838"), C("#9C86D8")

    # Capa alta, con el borde deshilachado.
    left = [(230, 40), (176, 74), (150, 150), (138, 226), (92, 296), (62, 420), (34, 560)]
    right = [(W - x, y) for x, y in reversed(left)]
    outline = spline(left, closed=False)
    hem = []
    x = 34
    while x < W - 34:
        hem += [(x, 566 + rnd.uniform(0, 14)), (x + 13, 616 + rnd.uniform(-20, 22))]
        x += 26
    mask = polygon_mask(SIZE, outline + hem + spline(right, closed=False))
    halo = scale_mask(mask.filter(ImageFilter.GaussianBlur(14 * SS)), 0.55)
    f.paint(halo, C("#6A56A8"))
    f.shape(mask, cloak, shade=cloak_dark, shade_shift=(58, 0), light=rim)

    # Pliegues.
    for x0, x1 in ((196, 128), (222, 196), (248, 284), (272, 352)):
        fold = Image.new("L", SIZE, 0)
        ImageDraw.Draw(fold).line(scaled(spline([(x0, 280), ((x0 + x1) / 2 + 6, 420), (x1, 590)], closed=False)),
                                  fill=190, width=int(5 * SS))
        f.clipped(mask, fold.filter(ImageFilter.GaussianBlur(1.5 * SS)), cloak_dark)

    # Capucha: borde, vacío y ojos.
    f.curve([(230, 72), (284, 104), (298, 172), (274, 236), (230, 264), (186, 236), (162, 172), (176, 104)],
            C("#574A8C"))
    f.curve([(230, 86), (274, 114), (286, 174), (264, 228), (230, 250), (196, 228), (174, 174), (186, 114)],
            C("#0E0D22"))
    for side in (-1, 1):
        x = 230 + side * 25
        f.glow(x, 172, 58, C("#B9A6F2"), 0.6)
        f.curve([(x - side * 13, 176), (x, 166), (x + side * 15, 160), (x + side * 6, 178), (x - side * 4, 182)],
                C("#F1ECFF"))

    # Manos largas que asoman de la capa.
    for side in (-1, 1):
        wrist = (230 + side * 46, 372)
        f.curve([(wrist[0] - 21, 352), (wrist[0] + 21, 352), (wrist[0] + 25, 392), (wrist[0] - 25, 392)],
                C("#574A8C"))
        for k in range(4):
            bx = wrist[0] + (k - 1.5) * 11
            f.stroke([(bx, 388), (bx - side * 3, 416), (bx - side * (12 - k * 2), 444 - abs(k - 1.5) * 6)],
                     lambda t: 8 * (1 - t) + 2, C("#C9BDEB"))

    save(f.img, "villain.png")


if __name__ == "__main__":
    make_aria()
    make_guide()
    make_villain()
