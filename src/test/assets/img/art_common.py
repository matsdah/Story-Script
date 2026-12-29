"""
Utilidades compartidas por make_backgrounds.py y make_sprites.py.

Todo se dibuja a SS veces el tamaño final y se reduce al guardar, así los
bordes quedan suaves. Las coordenadas de las funciones son las finales.
"""

from PIL import Image, ImageChops, ImageDraw, ImageFilter
import os

SS = 2
HERE = os.path.dirname(os.path.abspath(__file__))


def lerp(a, b, t):
    t = max(0.0, min(1.0, t))
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def hex_color(value):
    value = value.lstrip("#")
    return tuple(int(value[i:i + 2], 16) for i in (0, 2, 4))


def scaled(points):
    return [(x * SS, y * SS) for x, y in points]


def spline(points, closed=True, steps=14):
    """Curva de Catmull-Rom que pasa por todos los puntos."""
    n = len(points)
    out = []
    for i in range(n if closed else n - 1):
        if closed:
            p0, p1, p2, p3 = (points[(i + k) % n] for k in (-1, 0, 1, 2))
        else:
            p0, p1 = points[max(i - 1, 0)], points[i]
            p2, p3 = points[i + 1], points[min(i + 2, n - 1)]
        for s in range(steps):
            t = s / steps
            out.append(tuple(
                0.5 * (2 * p1[k] + (p2[k] - p0[k]) * t
                       + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t * t
                       + (3 * p1[k] - p0[k] - 3 * p2[k] + p3[k]) * t ** 3)
                for k in (0, 1)))
    if not closed:
        out.append(points[-1])
    return out


def gradient(size, stops):
    """Gradiente vertical. stops: [(posición 0..1, color), ...]."""
    w, h = size
    column = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(1, h - 1)
        for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
            if t <= t1:
                column.putpixel((0, y), lerp(c0, c1, (t - t0) / max(1e-6, t1 - t0)))
                break
        else:
            column.putpixel((0, y), stops[-1][1])
    return column.resize((w, h))


def polygon_mask(size, points):
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).polygon(scaled(points), fill=255)
    return mask


def ellipse_mask(size, cx, cy, rx, ry):
    mask = Image.new("L", size, 0)
    ImageDraw.Draw(mask).ellipse([(cx - rx) * SS, (cy - ry) * SS,
                                  (cx + rx) * SS, (cy + ry) * SS], fill=255)
    return mask


def scale_mask(mask, factor):
    return mask.point(lambda p: int(p * factor))


def add_glow(img, cx, cy, radius, color, strength=1.0):
    """Suma luz (modo screen) con caída suave alrededor de un punto."""
    small = Image.new("L", (256, 256), 0)
    pixels = small.load()
    for y in range(256):
        for x in range(256):
            d = ((x - 127.5) ** 2 + (y - 127.5) ** 2) ** 0.5 / 127.5
            if d < 1:
                pixels[x, y] = int(255 * strength * (1 - d) ** 2)
    side = int(radius * 2 * SS)
    falloff = small.resize((side, side), Image.BICUBIC)
    mask = Image.new("L", img.size, 0)
    mask.paste(falloff, (int((cx - radius) * SS), int((cy - radius) * SS)))
    light = Image.composite(Image.new("RGB", img.size, color),
                            Image.new("RGB", img.size, (0, 0, 0)), mask)
    return ImageChops.screen(img, light)


def save(img, name):
    final = img.resize((img.width // SS, img.height // SS), Image.LANCZOS)
    final.save(os.path.join(HERE, name), optimize=True)
    print("escrito", name)
