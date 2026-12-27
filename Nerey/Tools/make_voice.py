"""Гласът на капитана: синтезиран с Piper (български глас dimitar, обучен със записи CC0) и обработен като от стара лента.

Пускане: uv run --with piper-tts --with soundfile --with numpy --with scipy python Tools/make_voice.py
Само някои реплики: добави част от името им накрая, например Captain_B. Piper не повтаря интонацията си: не презаписвай одобрени реплики без нужда.
Моделът се сваля с fetch_assets.py. За истински запис сложи своите файлове върху SourceAssets/Audio/S_Captain_1.wav и S_Captain_2.wav.
"""
import subprocess
import sys

import numpy as np
import soundfile as sf

from make_sounds import ASSETS, RATE, band, fade, mono, pitch, save

VOICE = ASSETS / "Downloads" / "voice"
LINES = {
    "S_Captain_1": "Цербер слуша гласовете ни.", "S_Captain_2": "Затова ще го кажа на стария език.",
    # Втората лента: телефонният шифър за вратата на реактора. Същите групи са в TapeRecorder.cpp.
    "S_Captain_B_1": "Кодът за вратата на реактора е.", "S_Captain_B_2": "Шест.", "S_Captain_B_3": "Шест, шест, шест.", "S_Captain_B_4": "Седем, седем, седем.", "S_Captain_B_5": "Три, три.",
    "S_Captain_B_6": "Кодът не са точно тези числа, а шифър.", "S_Captain_B_7": "Може да бъде разгадан с всеки телефон с копчета.",
}


def tape(x):
    """Тясна честотна лента, леко наситена, и неравномерен ход на ролките."""
    x = band(x, 140, 4200)
    t = np.arange(len(x)) / RATE
    x = np.interp(t + 0.0009 * np.sin(2 * np.pi * 0.7 * t) + 0.00012 * np.sin(2 * np.pi * 6.3 * t), t, x)
    return np.tanh(2.2 * x / np.abs(x).max())


only = sys.argv[1] if len(sys.argv) > 1 else ""
for name, text in LINES.items():
    if only not in name:
        continue
    source, raw = VOICE / f"{name}.txt", VOICE / f"{name}.wav"
    source.write_text(text, encoding="utf-8")
    subprocess.run([sys.executable, "-m", "piper", "-m", str(VOICE / "bg_BG-dimitar-medium.onnx"), "--length-scale", "1.22", "-i", str(source), "-f", str(raw)], check=True)
    # По-бавно и малко по-ниско: възрастен, уморен човек.
    save(name, fade(tape(pitch(mono(raw), 0.92)), 0.02, 0.1), 0.8)
