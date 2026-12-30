"""Гласът на капитана и спасителят по радиото: синтезирани с Piper (български глас dimitar, обучен със записи CC0) и обработени като от стара лента и от далечна радиостанция.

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
    # Добрият край: отговорът по радиото. Изписан е така, както гласът го казва ясно: иначе преглъща „г“ и „ие“.
    "S_Radio_Voice": "Сиг налът, е при ет. Помощта, идва.",
    "S_Captain_B_6": "Кодът не са точно тези числа, а шифър.", "S_Captain_B_7": "Може да бъде разгадан с всеки телефон с копчета.",
}


def tape(x):
    """Тясна честотна лента, леко наситена, и неравномерен ход на ролките."""
    x = band(x, 140, 4200)
    t = np.arange(len(x)) / RATE
    x = np.interp(t + 0.0009 * np.sin(2 * np.pi * 0.7 * t) + 0.00012 * np.sin(2 * np.pi * 6.3 * t), t, x)
    return np.tanh(2.2 * x / np.abs(x).max())


def radio(x):
    """Тесен говорител, претоварен предавател и сигнал, който леко се губи."""
    x = band(x, 300, 3500)
    x = np.tanh(1.8 * x / np.abs(x).max())
    t = np.arange(len(x)) / RATE
    x = x * (0.88 + 0.12 * np.sin(2 * np.pi * 2.3 * t + 0.8) * np.sin(2 * np.pi * 0.61 * t))
    return band(x, 300, 3800)


only = sys.argv[1] if len(sys.argv) > 1 else ""
for name, text in LINES.items():
    if only not in name:
        continue
    source, raw = VOICE / f"{name}.txt", VOICE / f"{name}.wav"
    source.write_text(text, encoding="utf-8")
    subprocess.run([sys.executable, "-m", "piper", "-m", str(VOICE / "bg_BG-dimitar-medium.onnx"), "--length-scale", "1.25" if name == "S_Radio_Voice" else "1.22", "-i", str(source), "-f", str(raw)], check=True)
    if name == "S_Radio_Voice":
        # Друг човек: по-млад, по-висок и по-бодър от капитана.
        save(name, fade(radio(pitch(mono(raw), 1.05)), 0.02, 0.1), 0.8)
        continue
    # По-бавно и малко по-ниско: възрастен, уморен човек.
    save(name, fade(tape(pitch(mono(raw), 0.92)), 0.02, 0.1), 0.8)
