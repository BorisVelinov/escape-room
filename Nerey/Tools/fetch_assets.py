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
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "SourceAssets" / "Downloads"
HEADERS = {"User-Agent": "asset-script/1.0"}

# Poly Haven: име и резолюция
TEXTURES = {"green_metal_rust": "2k", "rusty_metal_04": "2k", "rusty_metal_05": "2k", "rust_coarse_01": "2k",
            "metal_plate": "2k", "denim_fabric_05": "1k", "scuffed_cement": "1k"}
MODELS = {name: "1k" for name in (
    "small_plastic_torch", "metal_toolbox", 
    "old_gas_mask", "retro_multimeter", "clipboard", "metal_stool_02",
    "pipe_wrench", "combination_wrench", "flathead_screwdriver", "life_jacket",
    "metal_jerrycan", "binder_notebook", "vintage_spacecraft_instrument")}

# archive.org, архивът на USC (Craig Smith), CC0
ARCHIVE = {
    "GOLD_TAPE_45_Submarine_Effects": [
        "G45-15-Hornlike Sub Alarm", "G45-17-Hum in Conning Tower", "G45-21-Submarine Interior General",
        "G45-30-Submarine Hatch Opening"],
    "GOLD_TAPE_32_Electricity": ["G32-11-Sparks from Panel", "G32-17-Electrical Buzz"],
    "GOLD_TAPE_31_Doors": ["G31-03-Huge Metal Door", "G31-15-Small Metal Door"],
    "SSE_Library_METAL": ["MOVEMENT/METLMvmt-GIRDERS_Steel girders wrench and tear; creaking metal_CS_USC"],
    "Red_Library_Metal": ["R16-30-Large Metal Squeak", "R16-31-Metal Clank and Ring"],
    "Red_Library_Footsteps_2": ["R10-56-Footsteps on Metal Staircase"],
}
OTHER = {"sounds/100-CC0-wood-metal-SFX.zip": "https://opengameart.org/sites/default/files/100-CC0-wood-metal-SFX.zip"}


def read(url, tries=4):
    try:
        return urllib.request.urlopen(urllib.request.Request(url, headers=HEADERS), timeout=120).read()
    except urllib.error.HTTPError as error:
        # archive.org понякога връща 500 и след малко пак работи.
        if error.code < 500 or tries <= 1:
            raise RuntimeError(f"{error.code}: {url}") from error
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
        done = sum(pool.map(fetch, jobs))
    print(f"{len(jobs)} files, {done / 1e6:.0f} MB downloaded")


if __name__ == "__main__":
    sys.exit(main())
