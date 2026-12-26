"""Гласът на капитана: синтезиран с Piper (български глас dimitar, обучен със записи CC0) и обработен като от стара лента.

Пускане: uv run --with piper-tts --with soundfile --with numpy --with scipy python Tools/make_voice.py
Моделът се сваля с fetch_assets.py. За истински запис сложи своите файлове върху SourceAssets/Audio/S_Captain_1.wav и S_Captain_2.wav.
"""
import subprocess
import sys

import numpy as np
import soundfile as sf

from make_sounds import ASSETS, RATE, band, fade, mono, pitch, save

VOICE = ASSETS / "Downloads" / "voice"
LINES = ("Цербер слуша гласовете ни.", "Затова ще го кажа на стария език.")


def tape(x):
    """Тясна честотна лента, леко наситена, и неравномерен ход на ролките."""
    x = band(x, 140, 4200)
    t = np.arange(len(x)) / RATE
    x = np.interp(t + 0.0009 * np.sin(2 * np.pi * 0.7 * t) + 0.00012 * np.sin(2 * np.pi * 6.3 * t), t, x)
    return np.tanh(2.2 * x / np.abs(x).max())


for number, text in enumerate(LINES, 1):
    source, raw = VOICE / f"line_{number}.txt", VOICE / f"line_{number}.wav"
    source.write_text(text, encoding="utf-8")
    subprocess.run([sys.executable, "-m", "piper", "-m", str(VOICE / "bg_BG-dimitar-medium.onnx"), "--length-scale", "1.22", "-i", str(source), "-f", str(raw)], check=True)
    # По-бавно и малко по-ниско: възрастен, уморен човек.
    save(f"S_Captain_{number}", fade(tape(pitch(mono(raw), 0.92)), 0.02, 0.1), 0.8)
