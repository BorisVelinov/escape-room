"""Тегли чуждите ресурси (всички CC0) в Nerey/SourceAssets/Downloads. Папката не влиза в Git.

Пускане: python Tools/fetch_assets.py
Източниците и лицензите са описани в docs/ASSETS.md.
"""
import hashlib
import json
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "SourceAssets" / "Downloads"
HEADERS = {"User-Agent": "asset-script/1.0"}

# Poly Haven: име и резолюция
TEXTURES = {"green_metal_rust": "2k", "rusty_metal_04": "2k", "rusty_metal_05": "2k", "rust_coarse_01": "2k",
            "metal_plate": "2k", "denim_fabric_05": "1k", "scuffed_cement": "1k",
            "walnut_veneer": "2k", "lacquered_cherry_wood": "1k", "poly_wool_herringbone": "1k", "cotton_jersey": "1k", "brown_leather": "1k",
            # Загадка 7: камъните пред външните камери
            "rock_boulder_cracked": "1k",
            # Загадка 8: скалите от двете страни на каналите
            "rock_face_03": "2k"}
# Снимки за рамките в каютата: изрязват се от панорами на Poly Haven
PANORAMAS = ("gray_pier", "white_cliff_top")
MODELS = {name: "1k" for name in (
    "small_plastic_torch", "metal_toolbox", 
    "old_gas_mask", "retro_multimeter", "clipboard", "metal_stool_02",
    "pipe_wrench", "combination_wrench", "flathead_screwdriver", "life_jacket",
    "metal_jerrycan", "binder_notebook", "vintage_spacecraft_instrument",
    "desk_lamp_arm_01", "alarm_clock_01", "round_spectacles", "seadogs_compass", "painted_wooden_chair_01",
    "modified_thermos", "vintage_binocular", "bronze_whale_statue", "pot_enamel_01", "vintage_electric_kettle", "wooden_spoon",
    "wooden_cutting_board", "chess_set", "lemon", "metal_jug", "carrot_cake",
    "pocket_watch", "vintage_lighter", "magnifying_glass_01", "small_oil_can_01", "medical_tape", "lightbulb_01", "cigarette_case",
    "rubber_duck_toy", "screwdriver")}

# archive.org, архивът на USC (Craig Smith), CC0
ARCHIVE = {
    "GOLD_TAPE_45_Submarine_Effects": [
        "G45-15-Hornlike Sub Alarm", "G45-17-Hum in Conning Tower", "G45-21-Submarine Interior General",
        "G45-30-Submarine Hatch Opening",
        # Загадка 7: въздухът от шахтите, помпите, водата по корпуса и ударите в дъното
        "G45-13-Submarine Torpedo Fire", "G45-16-Submarine Compressor Motor", "G45-31-Submarine Churn Underwater", "G45-35-Distant Explosions Underwater",
        # Загадка 8: сонарът, двигателите, машинният телеграф и ударът
        "G45-08-Sonar Blips", "G45-07-Close Sonar Blips", "G45-20-Submarine Motor Underwater", "G45-24-Submarine Interior Engine Room", "G45-28-Submarine Annunciator", "G45-11-Submarine Depth Charge"],
    "GOLD_TAPE_32_Electricity": ["G32-11-Sparks from Panel", "G32-17-Electrical Buzz"],
    "GOLD_TAPE_31_Doors": ["G31-03-Huge Metal Door", "G31-15-Small Metal Door"],
    "SSE_Library_METAL": ["MOVEMENT/METLMvmt-GIRDERS_Steel girders wrench and tear; creaking metal_CS_USC"],
    "Red_Library_Metal": ["R16-30-Large Metal Squeak", "R16-31-Metal Clank and Ring"],
    "Red_Library_Footsteps_2": ["R10-56-Footsteps on Metal Staircase", "R10-43-Footsteps on Hard Hollow Floor"],
    "GOLD_TAPE_53_54_Water": ["G53-16-Water Drip",
        # Загадка 9: мехурчетата, водата по капсулата, изскачането и тихият океан
        "G53-01-Quiet Surf", "G53-07-Surf with Wind", "G54-01-Water Splash and Splosh", "G54-06-Bubbles and Splashes", "G54-08-Reverberant Splash", "G54-29-Light Splashing on Bow", "G54-30-Waves Heard from Ship's Hold", "G54-32-Muffled Waves"],
    # Загадка 9: дишането на героя и металът на капсулата под вода
    "SSE_Library_AMBIENCE": ["UNDERWATER/AMBUndwtr_Aqualung underwater_CS_USC", "UNDERWATER/AMBUndwtr_Underwater metal clanking_CS_USC"],
    # Загадка 3: пара, скърцащ вентил, тътен
    "SSE_Library_WATER": ["STEAM/WATRStm_Steam or air hissing_CS_USC", "STEAM/WATRStm_Large burst of steam_CS_USC",
                          "FLOW/WATRFlow_Mountain stream gurgling and splashing_CS_USC", "FLOW/WATRFlow_large water flowing movement_CS_USC"],
    "GOLD_TAPE_27_Creaks": ["G27-02-Metal Squeak"],
    "Red_Library_Explosions": ["R29-03-Long Rumble for Earthquake or Explosion"],
    # Загадка 4: пращене в ефира
    "SSE_Library_COMMUNICATIONS": ["STATIC/COMStatic_Shortwave radio with electrical noises &_CS_USC"],
    "SSE_Library_CLOCKS": ["TICK/CLOCKTick_Bomb timing device; mechanical timer_CS_USC"],
}
OTHER = {"sounds/100-CC0-wood-metal-SFX.zip": "https://opengameart.org/sites/default/files/100-CC0-wood-metal-SFX.zip",
         # Загадка 9: тихото пиано на края, Centurion_of_war, CC0 (https://opengameart.org/content/emotional-piano-0)
         "sounds/emotional_piano_solo.ogg": "https://opengameart.org/sites/default/files/emotional_piano_solo_0.ogg",
         # Ръкописен шрифт с кирилица, SIL Open Font License
         "fonts/BadScript-Regular.ttf": "https://raw.githubusercontent.com/google/fonts/main/ofl/badscript/BadScript-Regular.ttf",
         # Гласът на капитана: Piper, български глас dimitar, обучен със записи CC0
         **{f"voice/bg_BG-dimitar-medium.{kind}": f"https://huggingface.co/rhasspy/piper-voices/resolve/main/bg/bg_BG/dimitar/medium/bg_BG-dimitar-medium.{kind}"
            for kind in ("onnx", "onnx.json")},
         # Китката на героя: Human Base Meshes на Blender Studio, CC0
         "hand/hand.zip": "https://download.blender.org/demo/asset-bundles/human-base-meshes/human-base-meshes-bundle-v1.4.1.zip"}


def read(url, tries=4):
    try:
        return urllib.request.urlopen(urllib.request.Request(url, headers=HEADERS), timeout=120).read()
    except urllib.error.HTTPError as error:
        # archive.org понякога връща 500 и след малко пак работи.
        if error.code < 500 or tries <= 1:
            raise RuntimeError(f"{error.code}: {url}") from error
        time.sleep(3)
        return read(url, tries - 1)
    except (urllib.error.URLError, ConnectionError, TimeoutError) as error:
        # Сървърът понякога къса връзката, когато има много заявки наведнъж.
        if tries <= 1:
            raise RuntimeError(f"{error}: {url}") from error
        time.sleep(3)
        return read(url, tries - 1)


def fetch(job):
    path, url, md5 = job
    if path.exists():
        return 0
    data = read(url)
    if md5 and hashlib.md5(data).hexdigest() != md5:
        raise RuntimeError(f"Bad checksum: {url}")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return len(data)


def texture_jobs(name, size):
    files = json.loads(read(f"https://api.polyhaven.com/files/{name}"))
    for kind in ("Diffuse", "nor_dx", "arm"):
        entry = files[kind][size]["jpg"]
        yield OUT / "textures" / f"{name}_{kind.lower()}.jpg", entry["url"], entry["md5"]


def model_jobs(name, size):
    entry = json.loads(read(f"https://api.polyhaven.com/files/{name}"))["gltf"][size]["gltf"]
    folder = OUT / "models" / name
    yield folder / f"{name}.gltf", entry["url"], entry["md5"]
    for path, info in entry["include"].items():
        yield folder / path, info["url"], info["md5"]


def panorama_job(name):
    url = json.loads(read(f"https://api.polyhaven.com/files/{name}"))["tonemapped"]["url"]
    return OUT / "panoramas" / f"{name}.jpg", url, None


def main():
    jobs = [(OUT / path, url, None) for path, url in OTHER.items()]
    for item, names in ARCHIVE.items():
        for name in names:
            url = f"https://archive.org/download/{item}/{urllib.parse.quote(name + '.wav')}"
            jobs.append((OUT / "sounds" / f"{name.rsplit('/', 1)[-1]}.wav", url, None))
    with ThreadPoolExecutor(12) as pool:
        for part in (pool.map(lambda a: list(texture_jobs(*a)), TEXTURES.items()),
                     pool.map(lambda a: list(model_jobs(*a)), MODELS.items())):
            for found in part:
                jobs += found
        jobs += pool.map(panorama_job, PANORAMAS)
        done = sum(pool.map(fetch, jobs))
    if not (OUT / "hand" / "human-base-meshes-bundle-v1.4.1").exists():
        zipfile.ZipFile(OUT / "hand" / "hand.zip").extractall(OUT / "hand")
    print(f"{len(jobs)} files, {done / 1e6:.0f} MB downloaded")


if __name__ == "__main__":
    sys.exit(main())
