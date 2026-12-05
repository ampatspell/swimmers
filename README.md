# Swimmers

An Arduino sketch for the [Waveshare RP2350-LCD-1.47-A](https://www.waveshare.com/wiki/RP2350-LCD-1.47-A), a small RP2350 board with a 1.47" 172×320 LCD. It shows a tiny prehistoric ocean in pixel art. Cavemen and cavewomen swim along the surface, a school of piranhas swims below them, and pterodactyls fly over now and then. A piranha that gets close enough to a caveman bites him and drags him under, and a pterodactyl that passes over one snatches him out of the water. Either way there's blood.

![A piranha has bitten a caveman and holds him under, with blood rising to the surface](screenshots/screenshot_4.png)
![A pterodactyl carries off a caveman, dripping blood into the water](screenshots/screenshot_5.png)
| ![Cavemen swimming, piranhas below, a pterodactyl overhead](screenshots/screenshot_1.png)
![A pterodactyl flies low over the swimmers](screenshots/screenshot_2.png)

The screenshots come straight from the board: `./tools/screenshot.py` asks the running sketch for its frame over USB serial and saves it as a PNG, scaled up 4×.

## Build and upload

You need the Arduino IDE (or `arduino-cli`) with the [Raspberry Pi Pico/RP2040/RP2350 core](https://github.com/earlephilhower/arduino-pico) and the [GFX Library for Arduino](https://github.com/moononournation/Arduino_GFX). The board is `rp2040:rp2040:generic_rp2350`, and its options and port are in `.vscode/arduino.yaml`.

```bash
./tools/upload.sh                    # build, upload and show the serial log
./tools/screenshot.py [--scale N]    # save the display to screenshots/screenshot_<n>.png (needs uv)
./tools/sprites/sprites.py           # turn the sprite sheet into C headers (needs uv)
```

## Code

The code is C-style C++ in `src/`. Each feature is a module with an opaque type: the ocean, its surface, the piranhas, the swimmers, the pterodactyls and the blood. The sprites are generated from `assets/cavemen-sprite-sheet.png`, the [Cavemen sprite sheet](https://opengameart.org/content/cavemen-sprite-sheet) from OpenGameArt. [CLAUDE.md](CLAUDE.md) describes the modules and the conventions.
