#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.11"
# dependencies = ["pillow==12.*", "pyserial==3.*"]
# ///
"""Takes a screenshot of the board's display and saves it as a PNG.

Asks the sketch for one over serial ('S', see base.cpp) and reads what it sends back (canvas_send in canvas.h). The
port comes from .vscode/arduino.yaml. Only one program can read the port: a log that ./tools/upload.sh left running is
stopped first, and the VS Code Serial Monitor tab has to be stopped by hand. Needs uv (it fetches the dependencies).

Usage: ./tools/screenshot.py [file.png] [--scale N]

Without a file it saves to screenshots/screenshot_<n>.png, with n one more than the highest there (from 1). Scale
is 1 by default.
"""

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

import serial
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
REQUEST = b"S"
HEADER = re.compile(rb"^SCREENSHOT (\d+) (\d+)$")
TIMEOUT_S = 5


def port_from_config() -> str:
    text = (ROOT / ".vscode" / "arduino.yaml").read_text()
    match = re.search(r"^port:\s*(\S+)", text, re.MULTILINE)
    if not match:
        sys.exit("port missing in .vscode/arduino.yaml")
    return match.group(1).replace("/dev/tty.", "/dev/cu.")  # opening cu. never waits for a carrier


def read_screenshot(port: str) -> Image.Image:
    with serial.Serial(port, timeout=TIMEOUT_S) as link:
        link.reset_input_buffer()
        link.write(REQUEST)
        deadline = time.monotonic() + TIMEOUT_S
        while True:  # skip log lines until the header
            if time.monotonic() > deadline:
                sys.exit(f"no screenshot from {port}; is the sketch running?")
            match = HEADER.match(link.readline().strip())
            if match:
                break
        width, height = int(match.group(1)), int(match.group(2))
        size = width * height * 2
        data = link.read(size)
        if len(data) != size:
            sys.exit(f"got {len(data)} of {size} bytes")
    rgb = bytearray(width * height * 3)
    for i in range(width * height):
        pixel = data[2 * i] | data[2 * i + 1] << 8
        r, g, b = pixel >> 11, (pixel >> 5) & 0x3F, pixel & 0x1F
        rgb[3 * i : 3 * i + 3] = (r * 255 // 31, g * 255 // 63, b * 255 // 31)
    return Image.frombytes("RGB", (width, height), bytes(rgb))


def next_path() -> Path:
    folder = ROOT / "screenshots"
    numbers = [int(m.group(1)) for p in folder.glob("screenshot_*.png") if (m := re.fullmatch(r"screenshot_(\d+)\.png", p.name))]
    return folder / f"screenshot_{max(numbers, default=0) + 1}.png"


def main() -> None:
    parser = argparse.ArgumentParser(description="Saves a screenshot of the board's display.")
    parser.add_argument("file", nargs="?", help="where to save it; screenshots/screenshot_<n>.png if left out")
    parser.add_argument("--scale", type=int, default=1, help="scale up by this, with square pixels")
    args = parser.parse_args()

    port = port_from_config()
    if subprocess.run(["pkill", "-f", f"^cat {port}"]).returncode == 0:
        print(f"Stopped the running log on {port}")
        time.sleep(0.5)  # let it release the port

    image = read_screenshot(port)
    if args.scale > 1:
        image = image.resize((image.width * args.scale, image.height * args.scale), Image.NEAREST)
    path = Path(args.file) if args.file else next_path()
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path)
    print(path)


if __name__ == "__main__":
    main()
