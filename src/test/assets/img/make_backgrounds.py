"""
Genera los fondos de la novela visual, de 1280x720:

  forest.png  el bosque al anochecer
  dawn.png    el mismo bosque, al amanecer
  cave.png    la cueva de la primera llama

Uso:  python make_backgrounds.py
"""

from PIL import Image, ImageDraw, ImageFilter
import math
import random

from art_common import (SS, add_glow, ellipse_mask, gradient, hex_color, lerp,
                        polygon_mask, save, scale_mask, scaled, spline)

W, H = 1280, 720
SIZE = (W * SS, H * SS)

DUSK = {
    "sky": [(0.0, "#161B45"), (0.32, "#3A3A78"), (0.56, "#8A5F92"),
            (0.72, "#E08E72"), (1.0, "#F2B27A")],
    "far": "#9A6A90", "near": "#12142F",
    "disc": (652, 116, 34, "#FBEBC8"), "disc_glow": ("#C9A6C8", 300, 0.6),
    "path": "#8C6A86", "stars": 130, "fireflies": 34,
}

DAWN = {
    "sky": [(0.0, "#6FA3C7"), (0.35, "#A9CBD2"), (0.6, "#F3DDB0"),
            (0.74, "#F9C98A"), (1.0, "#F7DDB0")],
    "far": "#B9C9A6", "near": "#1F4240",
    "disc": (640, 372, 58, "#FFF6DC"), "disc_glow": ("#FFD48A", 520, 0.75),
    "path": "#E7CFA0", "stars": 0, "fireflies": 0,
}


def _canopy(draw, rnd, x, y, spread, color):
    """Copa de un árbol: un racimo de elipses irregulares."""
    for _ in range(15):
        dx = rnd.uniform(-spread, spread)
        r = spread * rnd.uniform(0.28, 0.52)
        dy = rnd.uniform(-spread * 0.34, spread * 0.34) * (1 - abs(dx) / spread * 0.5)
        draw.ellipse([(x + dx - r) * SS, (y + dy - r * 0.72) * SS,
                      (x + dx + r) * SS, (y + dy + r * 0.72) * SS], fill=color)


def _trunk(draw, rnd, x, base, top, width, color):
    """Tronco con raíces y algunas ramas, dibujado de abajo hacia arriba."""
    lean = rnd.uniform(-0.05, 0.05) * (base - top)
    left, right = [], []
    for i in range(9):
        t = i / 8
        y = base + (top - base) * t
        half = width / 2 * (1 - 0.45 * t) + width * 0.75 * max(0, 0.12 - t) / 0.12
        cx = x + lean * t + math.sin(t * 5 + x) * width * 0.1
        left.append((cx - half, y))
        right.append((cx + half, y))
    shape = spline(left, closed=False) + spline(right, closed=False)[::-1]
    draw.polygon(scaled(shape), fill=color)
    for _ in range(4):
        t = rnd.uniform(0.42, 0.9)
        side = rnd.choice((-1, 1))
        sx, sy = x + lean * t, base + (top - base) * t
        length = width * rnd.uniform(1.6, 3.2)
        points = spline([(sx, sy), (sx + side * length * 0.5, sy - length * 0.28),
                         (sx + side * length, sy - length * 0.8)], closed=False,
                        steps=max(10, int(length)))
        for k, (px, py) in enumerate(points):
            r = width * 0.17 * (1 - k / len(points)) + 0.8
            draw.ellipse([(px - r) * SS, (py - r) * SS, (px + r) * SS, (py + r) * SS], fill=color)


def make_forest(name, palette, seed=11):
    rnd = random.Random(seed)
    img = gradient(SIZE, [(t, hex_color(c)) for t, c in palette["sky"]])
    draw = ImageDraw.Draw(img)

    for _ in range(palette["stars"]):
        x, y = rnd.uniform(0, W), rnd.uniform(0, 300)
        r = rnd.choice((0.6, 0.8, 1.0, 1.5))
        tone = lerp(img.getpixel((int(x * SS), int(y * SS))), (255, 244, 220), rnd.uniform(0.4, 0.95))
        draw.ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS], fill=tone)

    dx, dy, dr, disc = palette["disc"]
    glow, glow_radius, glow_strength = palette["disc_glow"]
    img = add_glow(img, dx, dy, glow_radius, hex_color(glow), glow_strength)
    img.paste(hex_color(disc), mask=ellipse_mask(SIZE, dx, dy, dr, dr))

    far, near = hex_color(palette["far"]), hex_color(palette["near"])

    # Cada capa: línea del suelo, cantidad de árboles, ancho de tronco y copa.
    layers = [
        (468, 26, 7, 46, 250), (492, 19, 12, 66, 205),
        (522, 12, 22, 100, 150), (566, 7, 40, 160, 85),
    ]
    for index, (ground, count, trunk, spread, crown) in enumerate(layers):
        color = lerp(far, near, (index / len(layers)) ** 0.85)
        draw = ImageDraw.Draw(img)
        ridge = [(-40, ground)]
        ridge += [(x, ground + rnd.uniform(-9, 9)) for x in range(40, W, 90)]
        ridge += [(W + 40, ground)]
        draw.polygon(scaled(spline(ridge, closed=False) + [(W + 40, H), (-40, H)]), fill=color)
        for i in range(count):
            x = (i + rnd.uniform(0.15, 0.85)) * (W + 120) / count - 60
            # Un claro en el centro, más ancho cuanto más cerca está la capa.
            gap = 70 + index * 85
            offset = x - W / 2
            if abs(offset) < gap:
                x = W / 2 + math.copysign(gap + abs(offset) * 0.5, offset)
            top = crown + rnd.uniform(-34, 34)
            _trunk(draw, rnd, x, ground + 12, top, trunk * rnd.uniform(0.8, 1.2), color)
            _canopy(draw, rnd, x, top - spread * 0.1, spread * rnd.uniform(0.85, 1.2), color)
        # Niebla al pie de la capa: separa los planos.
        fog = polygon_mask(SIZE, [(0, ground - 46), (W, ground - 46), (W, ground + 34), (0, ground + 34)])
        fog = scale_mask(fog.filter(ImageFilter.GaussianBlur(26 * SS)), 0.30 - index * 0.05)
        img.paste(lerp(far, hex_color(palette["sky"][3][1]), 0.45), mask=fog)

    # Sendero que se pierde en el claro.
    left = [(628, 486), (606, 520), (650, 562), (560, 628), (400, 730)]
    right = [(652, 486), (656, 520), (716, 562), (720, 628), (800, 730)]
    path = polygon_mask(SIZE, spline(left, closed=False) + spline(right, closed=False)[::-1])
    fade = gradient(SIZE, [(0, (0, 0, 0)), (0.66, (170, 170, 170)), (1, (50, 50, 50))]).convert("L")
    img.paste(hex_color(palette["path"]), mask=Image.composite(fade, Image.new("L", SIZE, 0),
                                                              path.filter(ImageFilter.GaussianBlur(3 * SS))))

    # Primer plano: dos troncos que enmarcan, follaje y pasto.
    draw = ImageDraw.Draw(img)
    front = lerp(near, (0, 0, 0), 0.25)
    _trunk(draw, rnd, 58, 760, -60, 116, front)
    _trunk(draw, rnd, 1262, 760, -60, 190, front)
    for x, y, spread in ((20, 0, 210), (250, -36, 130), (1270, 0, 220), (1050, -44, 140)):
        _canopy(draw, rnd, x, y, spread, front)
    for _ in range(330):
        x = rnd.uniform(-10, W + 10)
        height = 34 + 92 * abs(x / W - 0.5) * 2 * rnd.uniform(0.4, 1.0)
        bend = rnd.uniform(-20, 20)
        draw.polygon(scaled([(x - 3, H), (x + 3, H), (x + bend, H - height)]), fill=front)

    for _ in range(palette["fireflies"]):
        x, y = rnd.uniform(130, W - 130), rnd.uniform(300, 640)
        r = rnd.uniform(1.3, 2.6)
        img = add_glow(img, x, y, r * 11, hex_color("#F2A541"), 0.6)
        ImageDraw.Draw(img).ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS],
                                    fill=hex_color("#FFE9B0"))
    save(img, name)


def make_cave():
    rnd = random.Random(5)
    cx, cy = 640, 330
    img = Image.new("RGB", SIZE, hex_color("#5A3557"))
    img = add_glow(img, cx, cy, 460, hex_color("#F2A541"), 0.95)

    # Paredes: marcos de roca con un hueco irregular, del fondo hacia adelante.
    back, front = hex_color("#7A4660"), hex_color("#0F1028")
    rings = [(285, 190), (375, 238), (480, 292), (605, 352)]
    for index, (rx, ry) in enumerate(rings):
        points = []
        count = 46
        for i in range(count):
            angle = 2 * math.pi * i / count
            up = max(0.0, -math.sin(angle))
            # Arriba, los picos hacia adentro forman estalactitas.
            spike = (0.30 if i % 2 else 0.0) * up * rnd.uniform(0.4, 1.0)
            k = 1 + rnd.uniform(-0.05, 0.05) - spike
            points.append((cx + rx * k * math.cos(angle), cy + 14 + ry * k * math.sin(angle)))
        hole = polygon_mask(SIZE, spline(points, steps=6))
        color = lerp(back, front, ((index + 1) / len(rings)) ** 0.8)
        wall = Image.new("RGB", SIZE, color)
        wall = add_glow(wall, cx, cy, rx * 1.9, hex_color("#C96A3C"), 0.34 - index * 0.06)
        img = Image.composite(img, wall, hole)

    # Pedestal de piedra y la llama.
    draw = ImageDraw.Draw(img)
    stone, lit = hex_color("#3A2546"), hex_color("#C27A55")
    draw.polygon(scaled([(560, 560), (590, 420), (690, 420), (720, 560)]), fill=stone)
    draw.polygon(scaled([(576, 420), (704, 420), (694, 402), (586, 402)]), fill=lit)
    draw.polygon(scaled([(590, 420), (690, 420), (692, 430), (588, 430)]), fill=lerp(stone, lit, 0.5))
    img = add_glow(img, cx, 340, 250, hex_color("#F9B64F"), 0.85)
    for scale, color in ((1.0, "#F08A3C"), (0.72, "#F9BC55"), (0.42, "#FFF0C2")):
        flame = spline([(cx, 402 - 128 * scale), (cx + 21 * scale, 402 - 72 * scale),
                        (cx + 33 * scale, 402 - 30 * scale), (cx + 17 * scale, 402),
                        (cx - 17 * scale, 402), (cx - 33 * scale, 402 - 34 * scale),
                        (cx - 13 * scale, 402 - 74 * scale)])
        img.paste(hex_color(color), mask=polygon_mask(SIZE, flame).filter(ImageFilter.GaussianBlur(1.2 * SS)))

    for _ in range(26):
        x, y = cx + rnd.gauss(0, 130), rnd.uniform(120, 390)
        r = rnd.uniform(0.9, 2.1)
        ImageDraw.Draw(img).ellipse([(x - r) * SS, (y - r) * SS, (x + r) * SS, (y + r) * SS],
                                    fill=hex_color("#FFD58A"))
    save(img, "cave.png")


if __name__ == "__main__":
    make_forest("forest.png", DUSK)
    make_forest("dawn.png", DAWN)
    make_cave()
