"""
Genera los recursos de prueba simples que usan test_with_assets.story y
multi_scene_test.story: un fondo con figuras y dos tonos (WAV mono, 16 bits).

El arte y el sonido de la demostración salen de img/make_*.py y
audio/make_audio.py.

Uso:  python make_placeholders.py   (el fondo necesita Pillow)
"""

import math
import os
import struct
import wave

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
RATE = 44100


def make_background():
    img = Image.new("RGB", (800, 600))
    draw = ImageDraw.Draw(img)
    for y in range(600):
        t = y / 600
        draw.line([(0, y), (800, y)], fill=(int(20 + t * 40), int(40 + t * 60), int(100 + t * 80)))
    draw.ellipse([100, 100, 300, 300], fill=(255, 200, 100), outline=(255, 150, 50), width=3)
    draw.rectangle([500, 200, 700, 400], fill=(100, 255, 150), outline=(50, 200, 100), width=3)
    img.save(os.path.join(HERE, "img", "background.png"))
    print("escrito background.png")


def make_tone(name, duration, frequency):
    """Un tono que se apaga de a poco."""
    count = int(duration * RATE)
    with wave.open(os.path.join(HERE, "audio", name), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        for i in range(count):
            t = i / RATE
            value = int(32767 * 0.3 * max(0, 1.0 - t / duration) * math.sin(2 * math.pi * frequency * t))
            out.writeframes(struct.pack("<h", value))
    print("escrito", name)


if __name__ == "__main__":
    make_background()
    make_tone("effect.wav", 0.5, 880)
    make_tone("music.wav", 3.0, 220)
