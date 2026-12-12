#!/usr/bin/env python3
"""Run ESP32 compile checks and native tests against the included Maxim algorithm."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LIBRARIES = ROOT / ".arduino-libs"
BUILD = ROOT / "build"
BOARD_URL = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
PACKAGES = (
    "SparkFun MAX3010x Pulse and Proximity Sensor Library@1.1.2",
    "Adafruit SSD1306@2.5.13",
    "Adafruit GFX Library@1.12.1",
    "Adafruit BusIO@1.17.1",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cli", default=shutil.which("arduino-cli") or
                        r"C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe")
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    parser.add_argument("--install", action="store_true", help="Install pinned dependencies")
    parser.add_argument("--native-only", action="store_true", help="Skip ESP32 compile")
    args = parser.parse_args()
    env = dict(os.environ, ARDUINO_DIRECTORIES_USER=str(LIBRARIES))

    def cli(*options):
        subprocess.run([args.cli, *options], cwd=ROOT, env=env, check=True)

    if args.install:
        cli("lib", "update-index")
        cli("lib", "install", "--no-deps", *PACKAGES)
        if not args.native_only:
            cli("core", "update-index", "--additional-urls", BOARD_URL)
            cli("core", "install", "esp32:esp32@2.0.17", "--additional-urls", BOARD_URL)

    BUILD.mkdir(exist_ok=True)
    executable = BUILD / ("test_ppg.exe" if os.name == "nt" else "test_ppg")
    runtime = ["-static"] if os.name == "nt" else []
    subprocess.run([args.cxx, *runtime, "-std=c++11",
                    "-Ifirmware/PulseOximeter/src", "tests/test_ppg.cpp",
                    "firmware/PulseOximeter/src/maxim_algorithm.cpp", "-o", str(executable)],
                   cwd=ROOT, check=True)
    subprocess.run([str(executable)], check=True)
    if not args.native_only:
        sketches = ["firmware/PulseOximeter", "examples/I2CScanner", "examples/OLEDTest"]
        for sketch in sketches:
            print("Derleniyor", sketch, flush=True)
            cli("compile", "--fqbn", "esp32:esp32:esp32", sketch)


if __name__ == "__main__":
    main()
