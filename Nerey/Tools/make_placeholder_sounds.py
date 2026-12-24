"""Прави временните звуци на прототипа. Собствена работа, без чужди записи.

Пускане: python Tools/make_placeholder_sounds.py
"""
import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
OUT = Path(__file__).resolve().parent.parent / "SourceAssets" / "Audio"


def save(name, seconds, sample):
    values = [sample(i / RATE) for i in range(int(seconds * RATE))]
    peak = max(abs(v) for v in values) or 1.0
    data = b"".join(struct.pack("<h", int(v / peak * 26000)) for v in values)
    with wave.open(str(OUT / f"{name}.wav"), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes(data)


def tone(t, hz, harmonics=6):
    return sum(math.sin(2 * math.pi * hz * n * t) / n for n in range(1, harmonics + 1))


def ring(t, partials, decay):
    return sum(math.sin(2 * math.pi * hz * t) for hz in partials) * math.exp(-t * decay)


def noise(t=0):
    return random.uniform(-1, 1)


def alarm(t):
    # Цели периоди в 2 секунди, за да се върти без щракване.
    first = t < 1.0
    local = t if first else t - 1.0
    envelope = min(1.0, local / 0.03, max(0.0, (0.8 - local) / 0.08))
    return tone(t, 440 if first else 330) * max(0.0, envelope)


sparks = sorted(random.Random(7).uniform(0, 0.6) for _ in range(26))


def spark(t):
    crackle = sum(math.exp(-(t - s) * 260) for s in sparks if 0 <= t - s < 0.05)
    return noise() * (crackle + math.exp(-t * 14)) + 0.5 * tone(t, 100, 10) * math.exp(-t * 7)


def door(t):
    swing = math.sin(math.pi * min(t / 2.4, 1.0))
    creak = math.sin(2 * math.pi * (180 * t + 14 * math.sin(2 * math.pi * 3.1 * t)))
    return noise() * 0.25 * swing + creak * 0.3 * swing + 2.0 * ring(t, (58, 91, 143), 9)


if __name__ == "__main__":
    random.seed(1)
    OUT.mkdir(parents=True, exist_ok=True)
    save("S_Alarm", 2.0, alarm)
    save("S_Spark", 0.8, spark)
    save("S_Lever", 0.6, lambda t: 1.6 * ring(t, (70, 113), 16) + 0.5 * ring(t, (820, 1270, 2110), 22) + noise() * math.exp(-t * 60))
    save("S_Fuse", 0.18, lambda t: ring(t, (1450, 2300), 55) + noise() * math.exp(-t * 130))
    save("S_Pickup", 0.2, lambda t: ring(t, (520, 910), 38) + 0.6 * noise() * math.exp(-t * 70))
    save("S_Switch", 0.08, lambda t: ring(t, (2600,), 90) + noise() * math.exp(-t * 220))
    save("S_Door", 2.6, door)
