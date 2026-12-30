"""Прави звуците на играта от CC0 записите, свалени с fetch_assets.py. Резултатът е в SourceAssets/Audio.

Пускане: uv run --with soundfile --with numpy --with scipy python Tools/make_sounds.py
Само интрото, от вече готовите звуци: добави intro накрая. Само реактора: reactor. Само ракетния отсек: missile. Само баласта: ballast. Само мостика: helm. Само кулата, капсулата и края: escape.
"""
import io
import sys
import zipfile
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import butter, fftconvolve, resample, sosfiltfilt

RATE = 48000
ASSETS = Path(__file__).resolve().parent.parent / "SourceAssets"
TAPES = ASSETS / "Downloads" / "sounds"
PACK = zipfile.ZipFile(TAPES / "100-CC0-wood-metal-SFX.zip")
OUT = ASSETS / "Audio"


def mono(source):
    data, rate = sf.read(source, always_2d=True)
    data = data.mean(axis=1)
    return data if rate == RATE else resample(data, int(len(data) * RATE / rate))


def tape(name, start, end):
    path = next(p for p in TAPES.glob("*.wav") if p.name.startswith(name))
    return mono(path)[int(start * RATE):int(end * RATE)]


def pack(name):
    entry = next(n for n in PACK.namelist() if n.endswith(f"{name}.ogg"))
    return mono(io.BytesIO(PACK.read(entry)))


def band(x, low=None, high=None):
    if low:
        x = sosfiltfilt(butter(2, low, "highpass", fs=RATE, output="sos"), x)
    if high:
        x = sosfiltfilt(butter(3, high, "lowpass", fs=RATE, output="sos"), x)
    return x


def pitch(x, factor):
    """Под 1: по-ниско и по-бавно, като по-голям предмет."""
    return resample(x, int(len(x) / factor))


def fade(x, start=0.003, end=0.05):
    x = x.copy()
    a, b = int(start * RATE), int(end * RATE)
    x[:a] *= np.linspace(0, 1, a)
    x[-b:] *= np.linspace(1, 0, b)
    return x


def level(x, peak=1.0):
    return x * peak / np.abs(x).max()


def loudness(x, db):
    x = x * 10 ** (db / 20) / np.sqrt((x ** 2).mean())
    return np.tanh(x)


def loop(x, seconds):
    """Зацикля без щракване: краят прелива в началото."""
    n = int(seconds * RATE)
    head, tail = x[:n], x[-n:]
    ramp = np.sqrt(np.linspace(0, 1, n))
    return np.concatenate([head * ramp + tail * ramp[::-1], x[n:-n]])


def mix(*parts):
    """Части (секунда, звук)."""
    out = np.zeros(max(int(t * RATE) + len(x) for t, x in parts))
    for t, x in parts:
        out[int(t * RATE):int(t * RATE) + len(x)] += x
    return out


def room(x, seconds=0.7, amount=0.35):
    """Малко стоманено помещение: шум, който затихва, а високите честоти затихват по-бързо."""
    n = int(seconds * RATE)
    t = np.arange(n) / RATE
    noise = np.random.default_rng(3).standard_normal(n)
    tail = band(noise, 150, 1800) * np.exp(-t * 6 / seconds) + 0.5 * band(noise, 1800, 6000) * np.exp(-t * 12 / seconds)
    wet = fftconvolve(x, tail)
    dry = np.concatenate([x, np.zeros(n - 1)])
    return dry + amount * wet * np.abs(x).max() / np.abs(wet).max()


def save(name, x, peak=0.8):
    sf.write(OUT / f"{name}.wav", np.clip(level(x, peak), -1, 1), RATE, subtype="PCM_16")
    print(f"{name}: {len(x) / RATE:.2f} s")


def alarm():
    x = tape("G45-15", 1.6, 9.0)
    # Точният период на сигнала, за да не се усеща шевът.
    envelope = band(np.abs(x), None, 12)[::48]
    envelope = envelope - envelope.mean()
    match = np.correlate(envelope, envelope, "full")[len(envelope):]
    period = (450 + int(np.argmax(match[450:1100])) + 1) * 48
    overlap = 0.06
    body = x[:period * 6 + int(overlap * RATE)]
    print(f"alarm period {period / RATE:.3f} s")
    return loop(band(body, 180, 7000), overlap)


def intro():
    """Звукът на интрото от готовите звуци на играта. Времената са като на текстовете в IntroWidget.cpp."""
    length = 46.0
    out = np.zeros(int((length + 1) * RATE))
    ready = lambda name: mono(OUT / f"{name}.wav")

    def lay(name, at, volume, seconds=None, start=0.02, end=0.05, low=None, high=None):
        x = ready(name)
        if seconds:
            x = np.tile(x, int(seconds * RATE / len(x)) + 1)[:int(seconds * RATE)]
        if low or high:
            x = band(x, low, high)
        x = fade(x, start, min(end, len(x) / RATE * 0.9)) * volume
        k = int(at * RATE)
        x = x[:len(out) - k]
        out[k:k + len(x)] += x

    # Живият кораб
    lay("S_Hum", 0, 0.20, 33.5, 2.5, 3.5)
    lay("S_Rumble", 0, 0.30, 46, 1.5, 2.0)
    lay("S_Door", 6.2, 0.16, high=1400)
    for k in range(5):
        lay(f"S_Step_{k + 1}", 8.8 + k * 0.62, 0.10 + 0.02 * k, high=2500)
    # ЦЕРБЕР
    for at in (18.2, 18.5, 18.95):
        lay("S_Terminal_Key", at, 0.35)
    lay("S_Terminal_Ok", 19.8, 0.45)
    # Ремонтът
    lay("S_Knob", 24.4, 0.35)
    lay("S_Fuse", 25.6, 0.35)
    lay("S_Knob", 27.0, 0.3)
    # Пожарът: искра, тътен и алармата през стената
    lay("S_Spark", 28.9, 0.8)
    lay("S_Rumble", 29.0, 0.7, 10.5, 0.4, 0.6)
    for at, k in ((29.9, 1), (30.6, 3), (31.2, 2), (32.1, 1), (32.7, 3), (33.5, 2)):
        lay(f"S_Crackle_{k}", at, 0.4)
    lay("S_Alarm", 29.8, 0.30, 9.8, 0.3, 0.5, high=2200)
    # Газът
    lay("S_Steam_Burst", 33.8, 0.32, high=5000)
    lay("S_Steam", 34.2, 0.42, 5.3, 0.6, 0.9)
    # Тишината
    lay("S_Creak_2", 41.0, 0.35)
    save("S_Intro", fade(out[:int(length * RATE)], 0.5, 1.5), 0.75)


def reactor():
    """Загадка 5: бръмчене, помпи, лостове, предупредителен сигнал, аварийно спиране и връщането на тока."""
    ramp = lambda x, times, values: x * np.interp(np.arange(len(x)) / RATE, times, values)

    # Дълбоко бръмчене: корпусът на лодката, свален с октава, и мрежово бучене отдолу. Играта сменя силата и височината му.
    deep = level(band(pitch(tape("G45-17", 14.5, 33), 0.5), 25, 420))
    body = level(band(pitch(tape("G45-21", 25, 45), 0.7), 25, 160))
    size = min(len(deep), len(body), 24 * RATE)
    save("S_Reactor_Hum", loop(loudness(deep[:size], -12) + 0.6 * loudness(body[:size], -14), 3.0), 0.8)

    # Помпи: мотор с бавно биене от въртенето и вода в тръбите.
    motor = band(tape("G45-17", 14.5, 32.5), 90, 1800)
    t = np.arange(len(motor)) / RATE
    beat = 0.72 + 0.28 * np.sin(2 * np.pi * 3.0 * t) ** 3
    water = band(tape("WATRStm_Steam", 2, 20), 180, 900)
    size = min(len(motor), len(water))
    save("S_Reactor_Pumps", loop(loudness((motor * beat)[:size], -14) + 0.35 * loudness(water[:size], -18), 2.0), 0.7)

    # Лост: скрибуцане на зъбите, после тежко щракане в гнездото.
    slam = pack("metal_slam_01")
    for i, (start, factor) in enumerate(((1.08, 0.78), (1.30, 0.72), (1.18, 0.83)), 1):
        grind = level(band(pitch(tape("R16-30", start, start + 0.4), 0.8), 110, 2600), 0.30)
        clank = level(band(pitch(slam, factor), 45, 5200), 1.0)
        ring = level(band(pitch(tape("R16-31", 0.33, 0.62), 0.7 + 0.05 * i), 200, 5000), 0.32)
        save(f"S_Reactor_Lever_{i}", fade(room(mix((0, fade(grind[:int(0.3 * RATE)], 0.03, 0.12)), (0.2, clank), (0.215, ring)), 0.7, 0.3), 0.004, 0.2), 0.85)

    # Предупреждение: три къси сирени от същия тип като корабната, но по-ниски и накъсани, за да се различава от алармата.
    horn = band(pitch(tape("G45-15", 1.9, 2.7), 0.8), 250, 3200)
    pulse = fade(level(horn[:int(0.32 * RATE)]), 0.01, 0.05)
    save("S_Reactor_Warning", fade(room(mix(*((k * 0.46, pulse) for k in range(3))), 0.6, 0.25), 0.002, 0.2), 0.75)

    # Аварийно спиране: пръчките падат, а бръмченето гасне надолу.
    big = level(band(pitch(slam, 0.42), 28, 2200))
    size = int(3.2 * RATE)
    speed = np.interp(np.arange(size) / RATE, (0, 3.2), (1.0, 0.35))
    source = band(tape("G45-17", 15, 21), 35, 1500)
    falling = source[np.clip(np.cumsum(speed), 0, len(source) - 1).astype(int)]
    save("S_Reactor_Shutdown", fade(room(mix((0, big), (0.16, 0.7 * big), (0.05, 0.8 * level(ramp(falling, (0, 0.1, 3.2), (0, 1, 0))))), 1.2, 0.35), 0.001, 0.5), 0.95)

    # Токът се връща: прекъсвачите падат заедно с лампите (solved_delay в build_prototype.py), а машините се развъртат отдолу.
    size = int(9 * RATE)
    speed = np.interp(np.arange(size) / RATE, (0, 1, 6, 9), (0.3, 0.4, 1.0, 1.0))
    source = band(tape("G45-17", 14.5, 32), 35, 3500)
    rising = level(ramp(source[np.clip(np.cumsum(speed), 0, len(source) - 1).astype(int)], (0, 0.8, 5.5, 7, 9), (0, 0.35, 1, 0.8, 0)))
    rumble = level(ramp(band(tape("R29-03", 0.5, 9.5), 24, 260), (0, 0.4, 5, 9), (0.3, 1, 0.7, 0)))
    buzz = level(ramp(band(tape("G32-17", 6.5, 9.7), 45, 3500), (0, 0.05, 0.6, 3.2), (0, 1, 0.4, 0)))
    hits = [(at, power * level(band(pitch(slam, factor), 30, 3500))) for at, power, factor in
            ((0.0, 1.0, 0.5), (0.8, 0.8, 0.66), (1.6, 0.75, 0.7), (2.4, 0.7, 0.62), (3.0, 0.6, 0.72), (3.4, 0.5, 0.6), (3.8, 0.42, 0.68), (4.4, 0.36, 0.6), (5.0, 0.28, 0.66))]
    save("S_Reactor_Power", fade(room(mix((0, 0.75 * rising), (0, 0.8 * rumble), (0.05, 0.4 * buzz), *hits), 1.4, 0.35), 0.001, 1.2), 0.98)


def missile():
    """Загадка 6: бръмченето на отсека, тежките ключове, пружината, каишът, отвертката, капачетата, алармата и отмяната."""
    seconds = lambda x: np.arange(len(x)) / RATE
    ramp = lambda x, times, values: x * np.interp(seconds(x), times, values)
    slam, click = pack("metal_slam_01"), level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)])

    # Дълбоко бръмчене: корпусът, свален с повече от октава, с бавно биене като от големи трансформатори.
    deep = level(band(pitch(tape("G45-17", 14.5, 33), 0.42), 24, 260))
    body = level(band(pitch(tape("G45-21", 25, 45), 0.55), 24, 120))
    size = min(len(deep), len(body), 26 * RATE)
    beat = 0.82 + 0.18 * np.sin(2 * np.pi * 0.5 * np.arange(size) / RATE)
    save("S_Missile_Hum", loop((loudness(deep[:size], -12) + 0.7 * loudness(body[:size], -13)) * beat, 4.0), 0.8)

    # Ключ: резетата се търкаля, тежко щракане, после металът кънти. Връщането е по-късо и по-глухо.
    grind = level(band(pitch(tape("R16-30", 1.12, 1.5), 0.7), 110, 2400), 0.35)
    ring = level(band(pitch(tape("R16-31", 0.33, 1.1), 0.62), 140, 4200), 0.4)
    clack = level(band(pitch(slam, 0.86), 45, 5500))
    save("S_Launch_Key", fade(room(mix((0, 0.5 * click), (0.02, fade(grind[:int(0.36 * RATE)], 0.03, 0.12)), (0.36, clack), (0.375, ring), (0.41, 0.5 * click)), 1.3, 0.4), 0.002, 0.4), 0.95)
    save("S_Launch_Key_Back", fade(room(mix((0, fade(grind[:int(0.2 * RATE)], 0.01, 0.1)), (0.16, 0.8 * level(band(pitch(slam, 1.05), 60, 3000))), (0.17, 0.5 * ring)), 0.9, 0.35), 0.002, 0.3), 0.7)
    save("S_Launch_Key_In", fade(room(mix((0, 0.6 * level(pack("metal_close_01"))), (0.12, 0.7 * click), (0.24, click)), 0.6, 0.3), 0.001, 0.1), 0.6)

    # Пружина: метално скрибуцане, което се качва, докато се опъва, и звън, когато куката захапе.
    squeak = tape("G27-02", 9.35, 10.85)
    speed = np.interp(np.arange(int(0.75 * RATE)) / RATE, (0, 0.75), (0.75, 1.5))
    stretch = squeak[np.clip(np.cumsum(speed), 0, len(squeak) - 1).astype(int)]
    tone = np.arange(int(1.1 * RATE)) / RATE
    twang = sum(a * np.sin(2 * np.pi * f * tone * (1 + 0.02 * np.exp(-tone * 9))) * np.exp(-tone * d) for f, a, d in ((410, 1, 5), (873, 0.6, 7), (1490, 0.35, 10), (2310, 0.2, 14)))
    hook = level(band(pack("metal_hit_05"), 150, 6000))
    save("S_Launch_Spring", fade(room(mix((0, 0.45 * hook), (0.04, 0.7 * level(ramp(band(stretch, 300, 6500), (0, 0.1, 0.65, 0.75), (0, 0.5, 1, 0.3)))), (0.62, 0.8 * hook), (0.63, 0.55 * level(twang))), 1.0, 0.3), 0.001, 0.3), 0.75)

    leather = band(pitch(pack("wood_squeak_01"), 0.8), 150, 2200)
    save("S_Launch_Strap", fade(room(mix((0, 0.6 * level(fade(leather, 0.02, 0.1))), (0.3, 0.5 * click)), 0.4, 0.2), 0.002, 0.1), 0.45)
    clink = lambda factor: level(band(pitch(pack("metal_hit_05"), factor), 200, 8000))
    save("S_Launch_Driver", fade(room(mix((0, 0.5 * clink(1.2)), (0.24, clink(1.35)), (0.41, 0.6 * clink(1.5)), (0.52, 0.4 * clink(1.42)), (0.60, 0.25 * clink(1.6))), 0.9, 0.35), 0.001, 0.2), 0.65)

    save("S_Launch_Guard", fade(room(mix((0, 0.6 * click), (0.09, 0.8 * level(band(pitch(pack("metal_close_01"), 1.4), 250, 7000)))), 0.4, 0.2), 0.001, 0.05), 0.45)
    save("S_Launch_Switch", fade(room(mix((0, level(band(pitch(slam, 1.35), 90, 5000))), (0.012, 0.7 * click)), 0.8, 0.3), 0.001, 0.2), 0.75)

    # Гласна аларма: две ниски сирени и пауза. Опашката на ехото минава в началото, затова повторението е без шев.
    horn = band(pitch(tape("G45-15", 1.9, 2.75), 0.62), 140, 2600)
    pulse = fade(level(horn[:int(0.5 * RATE)]), 0.015, 0.08)
    call = room(mix((0, pulse), (0.62, 0.9 * level(fade(pitch(pulse, 0.84), 0.01, 0.08)))), 1.2, 0.3)
    size = int(2.4 * RATE)
    whole = np.zeros(size)
    for start in range(0, len(call), size):
        piece = call[start:start + size]
        whole[:len(piece)] += piece
    save("S_Launch_Alarm", whole, 0.85)

    # Отмяната: голямото реле пада и всичко угасва. Тишината след него я прави играта.
    drop = level(band(pitch(slam, 0.4), 26, 2600))
    save("S_Launch_Cancel", fade(room(mix((0, drop), (0.09, 0.7 * clack), (0.2, 0.5 * drop)), 1.2, 0.35), 0.001, 0.5), 0.98)


def ballast():
    """Загадка 7: капаците над главата, въздухът, глухият удар от дъното, скърцането, помпите, водата и пултът."""
    ramp = lambda x, times, values: x * np.interp(np.arange(len(x)) / RATE, times, values)
    slam, click = pack("metal_slam_01"), level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)])

    # Капакът се чува през корпуса: ключалките падат, тежкото крило стърже 3 секунди и опира. Колкото FReleaseTimeline::HatchOpen.
    locks = level(band(pitch(tape("G45-30", 2.5, 4.1), 0.6), 35, 1800))
    grind = level(ramp(band(pitch(tape("G31-03", 14.3, 17.0), 0.62), 28, 900), (0, 0.6, 3.4, 4.3), (0, 1, 0.8, 0)))
    groan = level(ramp(band(pitch(tape("METLMvmt", 29.8, 31.6), 0.5), 30, 1100), (0, 0.8, 2.4, 3.6), (0, 1, 0.7, 0)))
    stop = level(band(pitch(slam, 0.34), 24, 1300))
    save("S_Ballast_Hatch", fade(room(mix((0, 0.8 * locks), (0.5, 0.75 * grind), (0.7, 0.5 * groan), (3.85, stop), (4.0, 0.5 * stop)), 1.6, 0.4), 0.002, 0.8), 0.95)

    # Въздухът изхвърля ракетата: натиск, рев и мехурчета, които се качват покрай корпуса.
    shot = level(band(pitch(tape("G45-13", 1.0, 4.0), 0.8), 28, 3000))
    rush = level(ramp(band(tape("WATRStm_Large", 0.3, 6.3), 60, 2600), (0, 0.15, 1.6, 6), (0.3, 1, 0.55, 0)))
    churn = level(ramp(band(pitch(tape("G45-31", 8, 15), 1.15), 90, 1800), (0, 0.8, 2.5, 6), (0, 1, 0.8, 0)))
    save("S_Ballast_Air", fade(room(mix((0, level(band(pitch(slam, 0.38), 24, 900))), (0.02, 0.9 * shot), (0.05, 0.75 * rush), (0.4, 0.8 * churn)), 1.6, 0.35), 0.001, 1.0), 0.98)

    # Ударът в дъното: далечен подводен гръм без високи честоти, после тътенът минава през корпуса.
    boom = level(band(pitch(tape("G45-35", 24.0, 28.5), 0.7), 22, 260))
    thud = level(band(pitch(slam, 0.22), 20, 160))
    save("S_Ballast_Impact", fade(room(mix((0, thud), (0.03, 0.9 * boom), (0.9, 0.18 * level(band(pitch(tape("METLMvmt", 13.2, 15.0), 0.42), 30, 500)))), 2.0, 0.4), 0.001, 1.2), 0.98)

    # Корпусът скърца при наклон: по-дълго и по-ниско от обикновеното S_Creak.
    for i, (start, end, factor) in enumerate(((2.2, 4.6, 0.4), (13.2, 15.6, 0.36), (29.8, 32.2, 0.44), (40.6, 43.0, 0.38)), 1):
        save(f"S_Ballast_Creak_{i}", fade(room(fade(level(band(pitch(tape("METLMvmt", start, end), factor), 28, 1300)), 0.8, 1.8), 2.2, 0.8), 0.01, 0.8), 0.85)

    # Помпата: истински компресор от подводница, по-бавен, с биене на буталата.
    motor = band(pitch(tape("G45-16", 7, 20), 0.8), 40, 2800)
    beat = 0.78 + 0.22 * np.sin(2 * np.pi * 4.0 * np.arange(len(motor)) / RATE) ** 2
    deep = band(pitch(tape("G45-17", 14.5, 32), 0.6), 28, 200)
    size = min(len(motor), len(deep))
    save("S_Ballast_Pump", loop(loudness((motor * beat)[:size], -14) + 0.6 * loudness(deep[:size], -16), 2.0), 0.8)

    # Водата в тръбите: поток, затворен в стомана, с клокочене.
    flow = band(pitch(tape("WATRFlow_large", 1, 18), 0.7), 70, 1300)
    gurgle = band(pitch(tape("WATRFlow_Mountain", 2, 26), 0.62), 180, 1700)
    size = min(len(flow), len(gurgle))
    save("S_Ballast_Water", loop(loudness(flow[:size], -15) + 0.6 * loudness(gurgle[:size], -17), 3.0), 0.75)

    # Пултът: дълго стържене на лоста „ОСВОБОДИ“, щракването накрая, лостовете на помпите и бутоните.
    pull = level(band(pitch(tape("R16-30", 1.05, 2.0), 0.4), 70, 1900))
    save("S_Ballast_Pull", fade(room(mix((0, 0.6 * click), (0.05, 0.5 * fade(pull, 0.1, 0.5))), 0.8, 0.3), 0.002, 0.3), 0.6)
    clack = level(band(pitch(slam, 0.66), 38, 4200))
    save("S_Ballast_Release", fade(room(mix((0, clack), (0.05, 0.7 * click), (0.16, 0.5 * level(band(pitch(slam, 0.5), 30, 1600)))), 1.2, 0.35), 0.001, 0.4), 0.95)
    valve = level(band(pitch(tape("G27-02", 9.35, 10.2), 0.55), 300, 4200))
    save("S_Ballast_Lever", fade(room(mix((0, 0.25 * fade(valve[:int(0.35 * RATE)], 0.03, 0.15)), (0.24, level(band(pitch(slam, 0.92), 55, 4600))), (0.25, 0.4 * click)), 0.7, 0.3), 0.002, 0.2), 0.8)
    save("S_Ballast_Button", fade(room(mix((0, 0.8 * click), (0.05, 0.5 * level(band(pitch(pack("metal_close_01"), 1.2), 200, 5000)))), 0.3, 0.2), 0.001, 0.05), 0.55)

    # Аварийното изравняване: клаксон и отварящи се големи клапани.
    horn = band(pitch(tape("G45-15", 1.9, 2.9), 0.7), 160, 2600)
    pulse = fade(level(horn[:int(0.6 * RATE)]), 0.02, 0.1)
    burst = level(ramp(band(tape("WATRStm_Large", 0.3, 5.3), 50, 1800), (0, 0.3, 2.5, 5), (0, 1, 0.6, 0)))
    save("S_Ballast_Emergency", fade(room(mix((0, pulse), (0.8, pulse), (1.6, pulse), (1.0, 0.45 * burst), (1.1, 0.7 * level(band(pitch(slam, 0.4), 26, 1400)))), 1.4, 0.3), 0.002, 0.8), 0.9)
    save("S_Ballast_Done", fade(room(mix((0, level(band(pitch(slam, 0.5), 28, 1800))), (0.25, 0.6 * clack), (0.5, 0.5 * click)), 1.2, 0.35), 0.001, 0.5), 0.8)


def helm():
    """Загадка 8: сонарът, двигателите, водата по корпуса, щурвалът, машинният телеграф, заключването и ударът."""
    slam, click = pack("metal_slam_01"), level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)])
    ramp = lambda x, times, values: x * np.interp(np.arange(len(x)) / RATE, times, values)

    # Един импулс от истински запис, после той се губи в дълбокото.
    blip = band(pitch(tape("G45-08", 1.02, 1.62), 0.86), 420, 3200)
    peak = int(np.argmax(np.abs(blip)))
    blip = level(blip[max(0, peak - int(0.02 * RATE)):])
    ping = fade(ramp(blip, (0, 0.12, len(blip) / RATE), (1, 0.8, 0)), 0.003, 0.08)
    echo = band(ping, 420, 1500)
    save("S_Helm_Ping", fade(room(mix((0, ping), (0.62, 0.20 * echo), (1.05, 0.09 * echo)), 2.6, 0.55), 0.002, 1.2), 0.42)

    # Двигателите: мотор под вода и басът на машинното. Силата и височината ги мени играта.
    motor = band(pitch(tape("G45-20", 1.5, 34), 0.72), 38, 1500)
    deep = band(pitch(tape("G45-24", 20, 62), 0.7), 26, 190)
    size = min(len(motor), len(deep), 26 * RATE)
    beat = 0.86 + 0.14 * np.sin(2 * np.pi * 2.5 * np.arange(size) / RATE)
    save("S_Helm_Engine", loop(loudness(motor[:size] * beat, -17) + 0.9 * loudness(deep[:size], -14), 3.0), 0.8)
    churn = band(pitch(tape("G45-31", 8.5, 19), 0.75), 60, 1500)
    flow = band(pitch(tape("WATRFlow_large", 1, 18), 0.55), 50, 800)
    size = min(len(churn), len(flow))
    save("S_Helm_Flow", loop(loudness(churn[:size], -16) + 0.8 * loudness(flow[:size], -16), 2.5), 0.7)

    # Щурвалът: зъбно колело и маслен лагер. Телеграфът: истинският звънец и тежкият лост.
    squeak = level(band(pitch(tape("G27-02", 9.35, 10.2), 0.5), 180, 2600))
    ticks = [(0.05 + 0.075 * k, (0.55 if k % 2 else 0.4) * level(band(pitch(click, 0.8), 150, 3800))) for k in range(5)]
    save("S_Helm_Wheel", fade(room(mix((0, 0.16 * fade(squeak[:int(0.5 * RATE)], 0.08, 0.25)), *ticks), 0.5, 0.25), 0.002, 0.15), 0.55)
    bell = level(band(tape("G45-28", 13.66, 14.6), 250, 6000))
    clack = level(band(pitch(slam, 0.95), 55, 4600))
    save("S_Helm_Telegraph", fade(room(mix((0, 0.8 * clack), (0.02, 0.4 * click), (0.1, 0.34 * fade(bell, 0.002, 0.4))), 0.9, 0.3), 0.001, 0.4), 0.7)
    heavy = level(band(pitch(slam, 0.55), 32, 3000))
    save("S_Helm_Lock", fade(room(mix((0, 0.7 * heavy), (0.10, 0.5 * click), (0.34, heavy), (0.36, 0.6 * level(band(pitch(slam, 0.36), 26, 1200)))), 1.4, 0.35), 0.001, 0.5), 0.92)

    # Ударът: стомана в камък през целия корпус, стържене и тътен, който затихва.
    boom = level(band(pitch(tape("G45-11", 45.0, 49.6), 0.62), 22, 340))
    crash = level(band(pitch(slam, 0.26), 20, 900))
    scrape = level(ramp(band(pitch(tape("METLMvmt", 13.2, 16.0), 0.42), 28, 1100), (0, 0.4, 3.5, 6.0), (0, 1, 0.6, 0)))
    rumble = level(ramp(band(tape("R29-03", 2, 9), 24, 260), (0, 0.3, 3, 7), (0.2, 1, 0.6, 0)))
    save("S_Helm_Hit", fade(room(mix((0, crash), (0.02, 0.9 * boom), (0.2, 0.55 * scrape), (0.05, 0.7 * rumble)), 2.4, 0.4), 0.001, 1.4), 0.98)


def escape():
    """Загадка 9 и краят: люковете, коланите, взривните скоби, водата, дишането, ударната вълна, океанът и тихото пиано."""
    shape = lambda x, times, values: x * np.interp(np.arange(len(x)) / RATE, times, values)
    slam, click = pack("metal_slam_01"), level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)])
    noise = np.random.default_rng(12)

    # Блокираният люк: колелото опира, а тежкият капак само глухо отеква.
    thud = level(band(pitch(slam, 0.42), 30, 700))
    save("S_Tower_Blocked", fade(room(mix((0, 0.45 * level(band(pitch(tape("G27-02", 13.1, 13.6), 0.5), 200, 2600))), (0.12, thud), (0.5, 0.5 * level(band(pitch(slam, 0.5), 30, 900)))), 1.0, 0.35), 0.001, 0.4), 0.8)
    turn = level(band(pitch(tape("G27-02", 9.35, 10.85), 0.5), 120, 3200))
    grind = level(fade(band(tape("G31-03", 14.3, 16.4), 45, 3500), 0.2, 0.5))
    save("S_Tower_Open", fade(room(mix((0, 0.4 * fade(turn, 0.05, 0.3)), (0.5, 0.8 * level(band(pitch(slam, 0.7), 40, 3500))), (0.8, 0.6 * grind), (2.3, 0.6 * thud)), 1.2, 0.35), 0.005, 0.5), 0.85)

    # Коланът: плат през метал. Катарамата: къс пружинен език.
    cloth = band(noise.standard_normal(int(0.7 * RATE)), 700, 5200) * np.interp(np.arange(int(0.7 * RATE)) / RATE, (0, 0.08, 0.3, 0.42, 0.7), (0, 0.6, 1, 0.5, 0))
    save("S_Escape_Belt", fade(mix((0, 0.35 * level(cloth)), (0.05, 0.4 * level(band(pack("metal_hit_05"), 900, 7000)))), 0.002, 0.1), 0.45)
    save("S_Escape_Buckle", fade(room(mix((0, 0.7 * click), (0.045, level(band(pitch(pack("metal_close_01"), 1.35), 250, 7000)))), 0.2, 0.15), 0.001, 0.04), 0.7)

    # Взривната скоба: рязък пукот, тежка стомана и тътен през целия корпус.
    snap = level(band(noise.standard_normal(int(0.09 * RATE)) * np.exp(-np.arange(int(0.09 * RATE)) / RATE * 55), 400, 9000))
    punch = level(shape(band(pitch(tape("G45-35", 19.0, 22.0), 0.8), 22, 500), (0, 0.02, 1.0, 3.7), (0.3, 1, 0.5, 0)))
    save("S_Escape_Clamp", fade(room(mix((0, 0.7 * snap), (0.004, level(band(pitch(slam, 0.5), 30, 4200))), (0, 0.9 * punch), (0.42, 0.35 * level(band(pitch(pack("metal_hit_05"), 0.6), 120, 5000)))), 1.4, 0.35), 0.0005, 0.6), 0.97)
    fire = tape("G45-13", 0.4, 7.0)
    rumble = band(tape("R29-03", 1, 8), 22, 260)
    save("S_Escape_Boost", fade(mix((0, level(band(pitch(slam, 0.4), 24, 1800))), (0.02, 0.9 * level(shape(band(fire, 40, 5000), (0, 0.05, 2, 6.6), (0.2, 1, 0.7, 0)))), (0, 0.9 * level(shape(rumble, (0, 0.2, 3, 7), (0.3, 1, 0.6, 0))))), 0.001, 0.8), 0.97)
    churn = level(shape(band(tape("G45-31", 6, 13.5), 80, 4200), (0, 0.3, 4, 7.5), (0.3, 1, 0.7, 0)))
    save("S_Escape_Bubbles", fade(mix((0, churn), (0.1, 0.7 * level(shape(band(pitch(tape("G54-06", 5, 12.5), 0.75), 90, 3000), (0, 0.4, 5, 10), (0, 1, 0.6, 0))))), 0.05, 1.0), 0.85)

    # Дишането на героя, отблизо и глухо, както го чува самият той. Реже се точно в тишината между два дъха.
    save("S_Escape_Breath", loop(band(tape("AMBUndwtr_Aqualung", 17.25, 34.55), 110, 2100), 0.25), 0.7)
    muffled, hold = band(tape("G54-32", 5, 30), 28, 420), band(tape("G54-30", 6, 60), 28, 380)
    size = min(len(muffled), len(hold))
    save("S_Escape_Water", loop(loudness(muffled[:size], -17) + 0.8 * loudness(hold[:size], -17), 3.0), 0.75)

    # Ударната вълна: първо тишина в ушите, после целият корпус звънти.
    blast = level(shape(band(pitch(tape("G45-35", 52.0, 56.5), 0.55), 18, 380), (0, 0.05, 2, 8), (0.4, 1, 0.6, 0)))
    girder = level(shape(band(pitch(tape("METLMvmt", 13.2, 16.0), 0.6), 60, 2200), (0, 0.3, 2, 4.6), (0, 1, 0.5, 0)))
    save("S_Escape_Shock", fade(room(mix((0, blast), (0.02, 0.8 * level(band(pitch(slam, 0.3), 20, 1400))), (0.25, 0.5 * girder), (0, 0.9 * level(shape(rumble, (0, 0.1, 3, 7), (0.5, 1, 0.5, 0))))), 1.8, 0.3), 0.001, 1.5), 0.98)
    save("S_Escape_Shock_2", fade(mix((0, level(shape(band(pitch(tape("G45-35", 52.0, 56.5), 0.38), 16, 170), (0, 0.4, 3, 11), (0, 1, 0.7, 0)))), (0.2, 0.8 * level(shape(band(rumble, 20, 120), (0, 0.8, 4, 7), (0, 1, 0.6, 0))))), 0.05, 2.0), 0.9)
    # Стъклото: поредица от сухи пукания, които се забавят.
    ticks, at = [], 0.0
    for k in range(26):
        n = int(noise.uniform(0.004, 0.02) * RATE)
        one = noise.standard_normal(n) * np.exp(-np.arange(n) / n * 5)
        ticks.append((at, noise.uniform(0.25, 1.0) * level(band(np.pad(one, (0, 600)), 1800, 11000))))
        at += noise.exponential(0.012 + 0.006 * k)
    save("S_Escape_Crack", fade(room(mix(*ticks), 0.35, 0.25), 0.0005, 0.1), 0.75)

    big, small = tape("G54-08", 0.9, 5.4), tape("G54-01", 0.0, 6.0)
    save("S_Escape_Splash", fade(mix((0, level(band(big, 60, 9000))), (0.1, 0.8 * level(shape(small, (0, 0.1, 1.5, 6), (0.6, 1, 0.6, 0)))), (0.5, 0.5 * level(shape(band(tape("WATRFlow_Mountain", 2, 9), 300, 8000), (0, 0.3, 2, 7), (0, 1, 0.6, 0))))), 0.002, 1.2), 0.9)
    # Спокойният океан: леки плясъци по капсулата, далечни вълни и вятър.
    bow, surf, wind = tape("G54-29", 5, 45), tape("G53-01", 9, 50), band(tape("G53-07", 10, 52), 60, 900)
    size = min(len(bow), len(surf), len(wind))
    save("S_Escape_Ocean", loop(0.8 * loudness(band(bow[:size], 90, 6000), -21) + 0.8 * loudness(surf[:size], -22) + 0.8 * loudness(wind[:size], -22), 4.0), 0.6)

    # Дозиметърът: едно сухо щракване. Радиото: щракване, шум и сигнал, под който се чете отговорът.
    n = int(0.012 * RATE)
    save("S_Escape_Tick", fade(band(np.pad(noise.standard_normal(n) * np.exp(-np.arange(n) / RATE * 900), (0, 1200)), 1300, 9000), 0.0002, 0.01), 0.8)
    static = tape("COMStatic", 3, 9.2)
    tones = np.concatenate([np.sin(2 * np.pi * f * np.arange(int(d * RATE)) / RATE) * np.hanning(int(d * RATE)) ** 0.2 for f, d in ((980, 0.12), (1240, 0.12), (980, 0.2))])
    save("S_Escape_Radio", fade(mix((0, 0.5 * click), (0.03, 0.5 * level(shape(band(static, 350, 3800), (0, 0.1, 1.1, 1.4, 4.9, 5.2, 6.2), (0, 1, 1, 0.3, 0.3, 0.9, 0)))), (0.7, 0.22 * tones), (5.2, 0.4 * click)), 0.002, 0.2), 0.6)

    # Тихото пиано на края: приглушено, с дълго начало, за да влезе изпод вълните.
    data, rate = sf.read(TAPES / "emotional_piano_solo.ogg", always_2d=True)
    music = np.stack([band(resample(data[:, c], int(len(data) * RATE / rate)), 40, 7500) for c in (0, 1)], 1)
    music *= np.interp(np.arange(len(music)) / RATE, (0, 3, len(music) / RATE - 5, len(music) / RATE), (0, 1, 1, 0))[:, None]
    sf.write(OUT / "S_End_Music.wav", music * 0.5 / np.abs(music).max(), RATE, subtype="PCM_16")
    print(f"S_End_Music: {len(music) / RATE:.2f} s")


def main():
    if sys.argv[1:] == ["escape"]:
        return escape()
    if sys.argv[1:] == ["intro"]:
        return intro()
    if sys.argv[1:] == ["reactor"]:
        return reactor()
    if sys.argv[1:] == ["missile"]:
        return missile()
    if sys.argv[1:] == ["ballast"]:
        return ballast()
    if sys.argv[1:] == ["helm"]:
        return helm()
    OUT.mkdir(parents=True, exist_ok=True)
    save("S_Alarm", alarm())

    # Фон: далечно боботене без ток и живият кораб след връщането му.
    save("S_Rumble", loop(band(tape("G45-21", 25, 57), 28, 240), 3.0), 0.6)
    save("S_Hum", loop(band(tape("G45-17", 14.5, 33), 40, 6000), 2.0), 0.6)

    # Скърцане на корпуса: бавни, ниски откъси от огъната стомана.
    girders = "METLMvmt"
    for i, (start, end, factor) in enumerate(((2.2, 4.2, 0.55), (13.2, 15.4, 0.5), (29.8, 32.0, 0.6), (40.6, 42.8, 0.48)), 1):
        x = band(pitch(tape(girders, start, end), factor), 35, 1500)
        save(f"S_Creak_{i}", fade(room(fade(x, 0.5, 1.2), 1.8, 0.8), 0.01, 0.5))
    x = band(pitch(tape("R16-30", 1.08, 2.0), 0.5), 60, 2500)
    save("S_Creak_5", fade(room(fade(x, 0.02, 0.6), 1.8, 0.7), 0.01, 0.5), 0.6)

    # Стъпки по стоманен под.
    steps = tape("R10-56", 0, 7.3)
    for i, start in enumerate((1.18, 1.70, 2.22, 2.74, 3.27, 3.81, 4.85, 5.99), 1):
        x = band(steps[int(start * RATE):int((start + 0.42) * RATE)], 60, 5000)
        save(f"S_Step_{i}", fade(x, 0.004, 0.2), 0.7)

    # Искри: голямата дъга в таблото и малките от скъсания кабел.
    arc = band(tape("G32-11", 17.35, 18.75), 90)
    arc *= np.exp(-np.arange(len(arc)) / RATE * 2.6)
    bang = level(band(pitch(pack("metal_slam_01"), 0.7), None, 3000), 1.0)
    save("S_Spark", fade(room(mix((0, level(arc, 0.9)), (0, bang)), 0.6, 0.25), 0.001, 0.2), 0.95)
    for i, (start, length) in enumerate(((6.4, 0.35), (12.35, 0.5), (22.0, 0.28)), 1):
        x = band(tape("G32-11", start, start + length), 250)
        x *= np.exp(-np.arange(len(x)) / RATE * 7)
        save(f"S_Crackle_{i}", fade(x, 0.001, 0.08), 0.7)

    # Табло
    save("S_Fuse", fade(mix((0, 0.8 * level(pack("metal_close_01"))), (0.03, 0.4 * level(band(pack("tools_08"), None, 5000)))), 0.001))
    clunk = level(band(pitch(pack("metal_slam_01"), 0.75), 40, 4500))
    save("S_Lever", fade(room(mix((0, 0.35 * level(pack("metal_open_01"))), (0.3, clunk), (0.32, 0.5 * level(tape("R16-31", 0.33, 0.62)))), 0.5, 0.3), 0.001))
    buzz = band(tape("G32-17", 6.5, 9.7), 45, 3500)
    buzz *= np.interp(np.arange(len(buzz)) / RATE, (0, 0.05, 0.5, 1.4, 3.2), (0, 0.5, 0.35, 0.6, 0))
    save("S_PowerUp", fade(room(mix((0, 0.9 * clunk), (0.05, level(buzz, 0.5)), (0.55, 0.5 * clunk)), 0.9, 0.35), 0.001, 0.4))

    # Сейф: сърдито бръмчене при грешен код.
    wrong = band(tape("G32-17", 6.9, 7.65), 90, 4500)
    save("S_Wrong", fade(wrong * np.interp(np.arange(len(wrong)) / RATE, (0, 0.02, 0.28, 0.31, 0.37, 0.4, 0.75), (0, 1, 1, 0, 0, 1, 1)), 0.002, 0.05), 0.6)

    # Каюта и столова: будилник, капеща чешма, стъпки по линолеум.
    save("S_Clock", loop(band(tape("CLOCKTick", 5, 14), 300, 9000), 0.1), 0.5)
    save("S_Drip", loop(band(tape("G53-16", 6.0, 29.0), 200, 7000), 0.5), 0.6)
    soft = tape("R10-43", 0, 7)
    for i, start in enumerate((2.55, 3.11, 3.63, 4.17, 4.73, 5.29), 1):
        save(f"S_Soft_{i}", fade(band(soft[int(start * RATE):int((start + 0.38) * RATE)], 60, 2600), 0.004, 0.2), 0.55)

    # Дървени вратички и чекмеджета.
    save("S_Wood_Open", fade(mix((0, 0.5 * level(band(pack("wood_squeak_01"), 200, 5000))), (0.02, 0.7 * level(band(pack("wood_misc_03"), 80, 5000)))), 0.002, 0.08), 0.5)
    save("S_Wood_Close", fade(band(pack("wood_close_01"), 60, 5000), 0.002, 0.08), 0.6)

    # Врата: резетата се освобождават, после крилото се движи тежко и опира.
    hatch = level(tape("G45-30", 2.5, 4.1))
    grind = level(fade(band(tape("G31-03", 14.3, 17.0), 45), 0.3, 0.5), 0.55)
    stop = level(band(pitch(pack("metal_slam_01"), 0.55), None, 2500), 0.8)
    save("S_Door", fade(room(mix((0, fade(hatch, 0.002, 0.5)), (0.7, grind), (2.35, stop)), 1.0, 0.35), 0.001, 0.4), 0.9)
    save("S_Locker", fade(band(tape("G31-15", 2.7, 4.5), 80), 0.05, 0.3), 0.7)

    # Коридор с пара: съскане с нисък рев от налягането, вентили, претоварване и последната въздишка на тръбата.
    roar = band(tape("R29-03", 1, 21), 40, 500)
    hiss = tape("WATRStm_Steam", 2, 22)
    save("S_Steam", loop(level(hiss, 0.8) + level(roar, 0.4), 3.0), 0.7)
    body = tape("WATRStm_Large", 0.3, 6.8)
    rumble = band(tape("R29-03", 0.1, 6.6), 25, 350)
    shape = lambda x, times, values: x * np.interp(np.arange(len(x)) / RATE, times, values)
    slam = level(band(pitch(pack("metal_slam_01"), 0.45), 30, 1800))
    save("S_Steam_Burst", fade(room(mix((0, 0.8 * slam), (0.02, 0.8 * level(shape(body, (0, 0.1, 3, 6.5), (0.6, 1, 1, 0)))),
                                        (0.0, 0.9 * level(shape(rumble, (0, 0.05, 2.5, 6.5), (0.5, 1, 0.8, 0))))), 1.2, 0.3), 0.001, 0.6), 0.95)
    save("S_Steam_Stop", fade(band(tape("WATRStm_Large", 9.4, 13.4), 150), 0.05, 1.0), 0.45)
    for i, (start, end) in enumerate(((9.35, 10.85), (15.7, 17.2), (6.9, 8.1)), 1):
        squeak = level(band(pitch(tape("G27-02", start, end), 0.62), 500, 7000), 0.7)
        grind = level(band(pitch(tape("R16-30", 1.08, 2.0), 0.8), 90, 2500), 0.45)
        save(f"S_Valve_{i}", fade(room(mix((0.02, fade(squeak[:int(1.15 * RATE)], 0.03, 0.25)), (0, fade(grind, 0.05, 0.3))), 0.6, 0.3), 0.005, 0.2), 0.65)
    knock = level(band(pack("metal_hit_05"), 80, 4000))
    save("S_Valve_Jam", fade(room(mix((0, knock), (0.1, 0.5 * level(band(pitch(tape("G27-02", 13.1, 13.6), 0.55), 400, 6000))), (0.34, 0.6 * knock)), 0.5, 0.3), 0.001, 0.1), 0.7)

    # Радиорубка. Точката и тирето са точно колкото в MorseCode.h: 0.25 и 0.75 секунди.
    for name, seconds in (("S_Morse_Dot", 0.25), ("S_Morse_Dash", 0.75)):
        t = np.arange(int(seconds * RATE)) / RATE
        save(name, fade(np.sin(2 * np.pi * 720 * t) + 0.12 * np.sin(2 * np.pi * 1440 * t), 0.006, 0.008), 0.55)
    static = tape("COMStatic", 0, 11.8)
    crackle = band(static, 2300, 6000)
    motor = band(tape("G45-17", 14.5, 26.3), 60, 400)   # моторчето на ролките
    save("S_Tape_Noise", loop(level(band(tape("WATRStm_Steam", 4, 15.8), 350, 4500), 0.8) + level(crackle, 0.6) + level(motor, 0.12), 1.5), 0.8)
    save("S_Radio_Static", fade(band(static[:3 * RATE], 200, 6000), 0.02, 0.3), 0.55)
    # Тихо пращене от станцията, докато никой не я ползва.
    save("S_Radio_Idle", loop(band(tape("COMStatic", 0.5, 11.5), 1500, 5000), 1.0), 0.5)
    # Клавишът на магнетофона, щракането на филтъра и клавишите на терминала.
    click = level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)])
    save("S_Tape_Key", fade(room(mix((0, 0.5 * click), (0.05, level(band(pitch(pack("metal_close_01"), 1.25), 150, 5000), 0.9))), 0.25, 0.15), 0.001, 0.05), 0.6)
    save("S_Tape_Insert", fade(room(mix((0, 0.7 * level(pack("metal_close_01"))), (0.28, 0.5 * click), (0.42, 0.7 * click)), 0.3, 0.2), 0.001, 0.05), 0.55)
    save("S_Knob", fade(room(mix((0, level(band(pitch(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)], 0.7), 100, 4500))), (0.045, 0.5 * click)), 0.2, 0.12), 0.001, 0.03), 0.6)
    save("S_Terminal_Key", fade(mix((0, 0.8 * level(band(click, 300, 7000))), (0.03, 0.35 * click)), 0.001, 0.02), 0.5)
    save("S_Terminal_Ok", fade(room(mix((0, level(clunk, 0.7)), (0.05, level(buzz, 0.3)), (0.5, 0.4 * click)), 0.6, 0.3), 0.001, 0.3), 0.6)

    # Дребни
    save("S_Pickup", fade(band(pack("metal_hit_05"), 120, 6000), 0.001), 0.6)
    reactor()
    missile()
    ballast()
    helm()
    escape()
    save("S_Switch", fade(level(pack("lock_open_01")[int(0.035 * RATE):int(0.12 * RATE)]), 0.001, 0.03), 0.6)
    intro()


if __name__ == "__main__":
    main()
