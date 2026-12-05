# swimmers

Arduino sketch that tests the **Waveshare RP2350-LCD-1.47-A** (RP2350A, 1.47" 172x320 ST7789 LCD, WS2812 RGB LED). Board: `rp2040:rp2040:generic_rp2350`. Library: GFX Library for Arduino.

## Build

`arduino-cli` isn't on PATH; use the one bundled with the Arduino IDE. Board, options and port are in `.vscode/arduino.yaml`:

```bash
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile \
  --fqbn "rp2040:rp2040:generic_rp2350:$(sed -n 's/^configuration: //p' .vscode/arduino.yaml)" \
  --build-path build .
```

`./tools/upload.sh` builds and uploads, then shows the serial log with `cat` until Ctrl-C. It stops a previous run's log first; the VS Code Serial Monitor tab has to be stopped by hand before uploading. The log starts about 2 s after boot: `arduino-cli upload` would wait 5 s more without `upload.wait_for_upload_port=false`, and `arduino-cli monitor` takes 2 s to start.

`./tools/screenshot.py [file.png] [--scale N]` (needs `uv`) saves what's on the display, by default to `screenshots/screenshot_<n>.png`, numbered on from the highest there: it sends `S` over serial, and the base answers with the ocean's canvas (`canvas_send` in `canvas.h`). It stops a running log first, like `upload.sh`.

`LOG_*` (`src/base/util.h`) go over USB through `Serial`. `base_init` waits up to 2 s (`SERIAL_TIMEOUT_MS` in `base.cpp`) for something to open the port, so that `./tools/upload.sh` shows the log from the first line; without a reader the display stays dark that long.

## Ocean

The ocean (`src/ocean/ocean.h`) is water from 40% of the display's height down, with sky above. Its surface (`src/ocean/surface.h`) rises and falls with a slow tide and a faster swell, and small waves roll along it; how much and how fast is at the top of `surface.cpp`. A school of piranhas (`src/ocean/piranhas.h`, each one `src/ocean/piranha.h`) swims around in it, between a least and a most number of them (`app.cpp`): now and then one swims in from a side, or one swims out. A crowd of cavemen and cavewomen (`src/ocean/swimmers.h`, each one `src/ocean/swimmer.h`) swims the same way along the surface, half in the water and floating on it, over the fish, passing each other. A piranha whose mouth comes close to a caveman (not a cavewoman) bites him and holds on: both stay where they are while he struggles for a few seconds (`SWIMMER_STRUGGLE_MS` in `swimmer.h`), then he sinks out of sight and the piranha swims on. Only a caveman who is all on screen can be caught. One piranha of the school, the hunter, goes after the nearest caveman a little (it turns toward him more often and swims up toward him), and each pterodactyl flies a little up or down toward a caveman ahead of it; the app hands them where the cavemen are on every update, and how much is `HUNT_*` at the top of `piranha.cpp` and `pterodactyl.cpp`. Now and then a pterodactyl (`src/ocean/pterodactyls.h`, each one `src/ocean/pterodactyl.h`) flies across the sky, over everyone; if its feet come to a caveman, it snatches him and carries him off. Either way he bleeds (`src/ocean/blood.h`): a bitten one bursts, spurts blood up out of the water while he struggles and leaves a trail as he sinks, a snatched one bursts and drips from the pterodactyl's feet; drops fall through the air and spread into red clouds in the water that fade into it. How much, how often and how fast is at the top of `swimmer.cpp` and `pterodactyl.cpp`, how drops fall and clouds spread and fade at the top of `blood.cpp`. The app connects them in the swimmers' handlers (`bite`, `snatch`). The ocean draws them on a full-size canvas (`src/base/canvas.h`, 110 KB of RAM), which it copies to the display about 30 times a second. Where the water starts, how many fish, swimmers and pterodactyls there are and how large is at the top of `app.cpp`, which creates them and hands them to the ocean; how often each comes or goes at the top of `piranhas.cpp`, `swimmers.cpp` and `pterodactyls.cpp`; how fast the fish swim, how much they avoid each other and how often they bite is at the top of `piranha.cpp`; how close a piranha has to be to bite is `PIRANHA_REACH` in `piranha.h`, and a pterodactyl to snatch `PTERODACTYL_REACH` in `pterodactyl.h`; how fast people swim, bob and sink at the top of `swimmer.cpp`; how fast a pterodactyl flies and glides, and where it holds what it carries, at the top of `pterodactyl.cpp`.

The fish is drawn with the piranha of `src/sprites/generated/piranha.h`, a swimmer with the swimming animation of one of the four cavemen and cavewomen; see Sprites.

## Sprites

`tools/sprites/sprites.py` writes the animations of every sprite in `assets/cavemen-sprite-sheet.png` to `src/sprites/generated/<kind>.h`: caveman (dark, red), cavewoman (blonde, dark), flying machine, small fish, piranha and pterodactyl. Don't edit those. Run `./tools/sprites/sprites.py` (needs `uv`) after changing the sheet; where each animation is in the sheet, and what it's called, is at the top of the script. Each header has an enum of the kind's animations, `<KIND>_<ANIMATION>_FRAME_COUNT`, and a `SpriteSheet` (`src/sprites/sprite.h`) for each variant. Only headers that are included end up in flash.

`sprite_draw` (`src/sprites/sprite.h`) draws a frame of any of them, scaled up 1 to 8 times and mirrored if asked. It leaves what's around the sprite and under its transparent pixels as it is, so sprites can overlap, and keeps no state: the caller passes the sheet, place, animation and frame each time.

## Code style: modules with opaque types

Same conventions as the user's timetable sketch (`../timetable`) and Pebble C projects. Write C-style code in C++ files (the GFX library is C++, so modules are `.cpp`).

```
swimmers.ino                  #include "src/base/base.h"; setup() → base_init(), loop() → base_loop(base); nothing else
src/app.cpp/.h            what the device does: the ocean on the display
src/base/base.cpp/.h      the foundation: pins, starts the serial log and the display, owns the RGB LED, the temperature and the app
src/base/canvas.cpp/.h    an off-screen buffer to draw on like on the display; owned by the module that creates it
src/base/display.h        DisplayRef, the type of the library's display, and display_get_size
src/base/point.h          Point, an x and y in px (or px a second) for places and speeds
src/base/rgb_led.cpp/.h   the WS2812 LED, driven by PIO; owned by the base
src/base/temperature.cpp/.h  the chip's built-in temperature sensor; owned by the base
src/base/util.h           logging, guards
src/ocean/ocean.cpp/.h   water with sky above, fish that swim around in it, people on top and pterodactyls over it; owned by the app
src/ocean/surface.cpp/.h  the water's surface, which rises and falls, with waves; owned by the app, drawn by the ocean, floated on by the swimmers
src/ocean/piranhas.cpp/.h  the school of fish in the water, which come and go; owned by the app, moved and drawn by the ocean
src/ocean/piranha.cpp/.h  one fish, which swims with the others of its school; owned by the school
src/ocean/swimmers.cpp/.h  the people who swim on top of the water, who come and go; owned by the app, moved and drawn by the ocean
src/ocean/swimmer.cpp/.h  one of them, a caveman or cavewoman; owned by the crowd
src/ocean/pterodactyls.cpp/.h  the pterodactyls that fly over now and then; owned by the app, moved and drawn by the ocean
src/ocean/pterodactyl.cpp/.h  one of them, which flies across once; owned by the flock
src/ocean/blood.cpp/.h    drops of blood that fly and spread out in the water; owned by the app, bled into by the swimmers and pterodactyls, moved and drawn by the ocean
src/sprites/sprite.cpp/.h  the types of the generated sprites, and sprite_draw for any of them; no state
src/sprites/generated/<kind>.h  each sprite's pixels, palettes and animations; generated, see Sprites
src/<folder>/<name>.cpp/.h  one feature each
```

All code lives in `src/` (Arduino compiles `src/` recursively; other subfolders are ignored). Include siblings as `"name.h"`, and across folders by relative path (`"../ticker/ticker.h"`, `"../base/util.h"`). `Ticker` below is an example, not a module here.

### Header

```cpp
#pragma once

#include <Arduino.h>

typedef struct Ticker *TickerRef;   // opaque: struct is only defined in ticker.cpp

typedef void (*TickerHandler)(uint32_t now, void *context);

// What it wraps, when the handler runs, ownership and limits.
TickerRef ticker_init(uint32_t interval_ms, TickerHandler handler, void *context);
void ticker_deinit(TickerRef ticker);
```

- Handle type is `<Name>Ref`, a pointer to an incomplete `struct <Name>`. Callers never see fields.
- Functions are `<name>_<verb>`: `_init`, `_deinit`, `_get_<x>`, `_set_<x>`.
- Callbacks always carry a `void *context`, passed at init and handed back on every call.
  - One callback: `typedef void (*<Name>Handler)(..., void *context);`
  - Several: a struct of function pointers passed by value; any member may be NULL.
- UI components take one options struct by value, each field commented (units, constraints).
- Document non-obvious behaviour in the header comment: when handlers fire (and don't), what 0/NULL means.
- End the `_init` comment with who owns it, e.g. `// Owned by the app (app.h).` (or who creates it and who it's handed to).
- No classes, no `new`/`delete`, no exceptions, no STL in module APIs.

### Implementation

```cpp
#include "ticker.h"
#include "../base/util.h"

struct Ticker {
  uint32_t interval_ms;
  uint32_t last_ms;
  TickerHandler handler;
  void *context;
};

static void prv_fire(TickerRef ticker) { ... }   // private: prv_ prefix

TickerRef ticker_init(uint32_t interval_ms, TickerHandler handler, void *context) {
  GUARD_OPTIONS(interval_ms > 0, "Ticker interval must be > 0");
  ALLOC_REF(TickerRef, ticker);
  ticker->interval_ms = interval_ms;
  ticker->handler = handler;
  ticker->context = context;
  return ticker;
}

void ticker_deinit(TickerRef ticker) {
  if (!ticker) {
    return;
  }
  free(ticker);
}
```

- Includes: own header first, then `util.h`, then library headers.
- Allocate with `ALLOC_REF(<Name>Ref, name)` (util.h): declares `name`, `calloc`s the struct zeroed, and logs and returns NULL if there's no memory. Allocate the struct first, before creating anything it holds. Structs hold only plain data and pointers.
- Validate options at the top of `_init` with `GUARD_OPTIONS(<what valid options look like>, fmt, ...)` (util.h; logs and returns NULL). When something created later in `_init` fails, clean up with the module's own `_deinit` and return NULL: `GUARD_INIT(app->ticker, app_deinit, app)` (util.h). The struct is zeroed and every `_deinit` takes NULL, so it frees just what was created so far.
- Every public function is NULL-safe: `_deinit(NULL)` is a no-op, getters return 0/NULL, setters return.
- Setters return early when the value is unchanged; state setters call their change handler only on a real change.
- Call handlers only if non-NULL: `if (x->handler) x->handler(..., x->context);`
- Static functions use `prv_`, file-level statics use `s_`.
- Global hardware/services (display, RGB LED) get one owning module. Modules keep no `static s_<name>` instance and don't refuse a second `_init`: its owner (`Base`, `App`, or the module it belongs to) creates it once and holds the only ref; say "create only one" in the header when a second would clash.
- Arduino has no event loop: modules that need time get a `<name>_update(ref)`, which drives their handlers. `base_loop` calls `app_update` (state and input, no drawing) and `app_draw`; the app passes on to its features' `<name>_update` and `<name>_draw`.
- `<name>_draw` runs on every loop, so it returns early unless something changed (`is_dirty`, set at init and on a change). Don't `delay()` in modules: compare `millis()` in `_update`, with `has_elapsed(now, since_ms, duration_ms)` (util.h).
- The sketch creates `Base`, which creates `App`, which creates the features. `Base` holds the hardware refs, `App` the features' refs; each converts between its modules in its handlers. Deinit in reverse order of init.

### Formatting

Run `./tools/format.sh` after changing code: it runs `clang-format` (from Homebrew) on `swimmers.ino` and everything in `src/`.

`./tools/cloc.sh` counts the lines of `swimmers.ino`, `src/` and `tools/` with `cloc` (from Homebrew), without the generated sprite headers; options are passed on, e.g. `--by-file`.

`.clang-format`: LLVM base, `IndentWidth: 2`, `UseTab: Never`, `PointerAlignment: Right`, `ColumnLimit: 140`, `AllowShortFunctionsOnASingleLine: None`.
