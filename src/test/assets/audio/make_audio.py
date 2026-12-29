"""
Genera el sonido de la novela visual (WAV mono, 16 bits):

  night.wav  arpegio nocturno de 16 segundos, pensado para repetirse sin corte
  chime.wav  campanita corta

Uso:  python make_audio.py
"""

from array import array
import math
import os
import wave

RATE = 22050
HERE = os.path.dirname(os.path.abspath(__file__))


def frequency(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


def pluck(buffer, start, midi, volume, decay, wrap):
    """Suma una nota. Con wrap, la cola sigue al principio del buffer."""
    step = 2 * math.pi * frequency(midi) / RATE
    for i in range(int(decay * 5 * RATE)):
        position = int(start * RATE) + i
        if position >= len(buffer):
            if not wrap:
                break
            position %= len(buffer)
        t = i / RATE
        envelope = min(1.0, t / 0.008) * math.exp(-t / decay)
        tone = math.sin(step * i) + 0.32 * math.sin(2 * step * i) * math.exp(-t * 3)
        buffer[position] += volume * envelope * tone


def save(name, buffer, peak):
    top = max(abs(sample) for sample in buffer)
    data = array("h", (int(sample / top * peak * 32767) for sample in buffer))
    with wave.open(os.path.join(HERE, name), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(data.tobytes())
    print("escrito", name)


def make_night():
    buffer = [0.0] * (16 * RATE)
    # Re menor, Si bemol, Fa y La menor: cuatro segundos cada uno.
    chords = [(38, (62, 65, 69, 74)), (34, (62, 65, 70, 74)), (41, (60, 65, 69, 72)), (45, (60, 64, 69, 76))]
    pattern = (0, 2, 1, 3, 2, 1, 2, 0)
    for bar, (bass, notes) in enumerate(chords):
        pluck(buffer, bar * 4, bass, 0.5, 1.5, True)
        pluck(buffer, bar * 4 + 2, bass + 12, 0.22, 1.1, True)
        for i, note in enumerate(pattern):
            pluck(buffer, bar * 4 + i * 0.5, notes[note], 0.2 if i % 4 else 0.27, 0.8, True)
    save("night.wav", buffer, 0.42)


def make_chime():
    buffer = [0.0] * int(1.6 * RATE)
    for start, note in ((0.0, 81), (0.09, 88), (0.2, 93)):
        pluck(buffer, start, note, 0.5, 0.28, False)
    save("chime.wav", buffer, 0.4)


if __name__ == "__main__":
    make_night()
    make_chime()
