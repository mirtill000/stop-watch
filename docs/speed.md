# Speed 0.40.0

Requested by the user after trying the device: games at 14-19 frames per second, and a menu that lags.
Status: 0.40.0 tried on the device, "it all works" reported by the user; 0.40.1 (Lighthouse) compiled and seen in the simulator.

## Measured on the device

Reported by the user from Check-up, with 0.40.0. With 0.39.0 the games made 14-19 frames per second.

| Game | Frames per second | Slowest picture |
|---|---|---|
| Sky Glider | 43 | 27 ms |
| Safe Cracker | 43 | 77 ms |
| Gyro Pong | 37 | 32 ms |
| Lighthouse | 23 | 50 ms |

The display takes 4 to 7 ms of the 23 to 43 ms of a picture: 6 of 43 in Lighthouse, 4 of 27, 7 of 23 and 5 of 23 in the others. What is
left is drawing.

With 0.41.x, from the user:

| Game | Frames per second | Slowest picture | Display |
|---|---|---|---|
| Bricks | 67 | 19 ms | 3 of 14 ms |
| Beat Tap | 60 | 20 ms | 3 of 16 ms |
| Snake | 55 | 54 ms | 3 of 18 ms |
| Paper Pilot | 33 | 38 ms | 4 of 30 ms |
| Sky Glider | 23 | 54 ms | 5 of 43 ms |

After it, on 2027-01-01, from the user. The version was not told:

| Game | Frames per second | Slowest picture |
|---|---|---|
| Marble Maze | 55 | 20 ms |
| Mail Plane | 41 | 67 ms |
| Paper Pilot | 36 | 31 ms |
| Final Approach | 34 | 33 ms |
| Sky Glider | 26 | 50 ms |

## Sky Glider, 0.43.1

Status: compiled and seen in the simulator, **not measured on the device**. The real drawing code ran in QEMU for 40 seconds of flight, with a
pilot that goes through the rings. Thousands of instructions for a picture:

| Part | 0.43.0 | 0.43.1 | How |
|---|---|---|---|
| Landscape | 531 | 186 | `gfx::BandPainter`: whole rows, two pixels at a time, and not what the round glass hides (a fifth) |
| Rings | 350 | 223 | far ones with 10 or 12 parts instead of 18, sine and cosine only once |
| Trees and fields | 290 | 236 | trunks only up to the leaves |
| Glider | 206 | 118 | lines, below |
| Points, time, boost | 173 | 155 | round rectangles, below |
| Whole picture, average | 1587 | 945 | |
| Whole picture, worst | 2051 | 1224 | |

- Lines of `gfx::smooth`, for every screen: beside the line the distance needs no square root, and only the edges are calculated. Compared
  with those before on 20000 random shapes: lines as wide at both ends and round rectangles are the same, at most one level of color apart;
  18 lines with very different ends got a few pixels that were missing.
- Landscape and trees are also those of Final Approach.
- 1.6 million instructions are less than 10 ms at 240 MHz, but about 33 went to something else than the display. QEMU does not know the
  waits for the large memory, where the canvas and the program are: they are probably the rest. So Check-up now tells
  "Draw N, display M of K ms": what is left is moves, sensors, touch and sound.
- Not the sound: the double precision of `audio.cpp` is used only when one starts.
- Found and left: a text of four digits costs 50 thousand instructions, in `LVGLFont` of M5GFX. It is in every game. Done in 0.47.0 with
  `gfx::CanvasFont`, a quarter of the time in the simulator: `docs/everywhere.md`.

## Edges and landscapes, 0.42.0

Sky Glider went from 43 to 23. The cause was not established: the two versions were not compared on the same scene, and near the ground,
with trees and a ring close by, there is more to draw than high in the sky. What was slow while drawing is known:

- For each pixel of a smooth edge the library passes through five functions, that prepare a copy, read, mix and write. `gfx::smooth`
  (`common/gfx/smooth_shapes.cpp`) writes in the memory of the canvas, for circles, round rectangles and wide lines: so for every
  screen, not only for the games. Compared on 40000 random shapes with those of the library: 2 pixels were different by more than
  one level of color, both missed by the library.
- `flight::drawLandscape()` filled sky, haze and ground one over the other: now each pixel is written once.
- Paper Pilot drew its hills by columns, one over the other: `gfx::fillBetween()` does it by rows, that are near in the memory.

Time to draw, measured in the simulator on the same scene. The device has another proportion: to be measured there.

| Game | 0.41.1 | 0.42.0 |
|---|---|---|
| Sky Glider | 194 us | 97 us |
| Paper Pilot | 122 us | 89 us |

## Lighthouse, 0.40.1

`fillArc` of M5GFX tries every pixel of the half circle: the light took about a million instructions, twice in each picture, more than
all the rest. `gfx::Sector` finds the two ends of each row: 14 times fewer instructions (74 thousand), and the same pixels in 28 slices
compared in QEMU and in `tests/sector_test.cpp`. Use it for each large slice. Frames per second to be measured again.

## Where the time went

At 14-19 frames per second a picture takes 52-71 ms. In the simulator, enlarging a picture and sending it took about four times as
long as drawing it, in the games and in the menu, and it was done in full even when only an icon moved. The rest is drawing, and
code and icons that are read from a slow flash (DIO, 80 MHz) each time they are not in the cache.

## What changed

| Item | How |
|---|---|
| Only what changed | `round_screen::Shown` keeps a 32-bit number for each part of 20 pixels of the canvas in each strip, about 3 KB of internal memory. A strip that is the same is skipped, another one is sent only from the first part that changed to the last. It is forgotten when the panel loses its picture |
| Enlargement | equal pixels are filled two at a time, only different colors are mixed |
| Two cores | each one takes the next strip as soon as it is free; before they waited for each other at each pair |
| Program in PSRAM | `CONFIG_SPIRAM_XIP_FROM_PSRAM`: copied there at startup, from an 8-line memory instead of a 2-line one |
| Buttons | a press counts at once, and the bounces are ignored after it; before it waited for the next picture |
| Touch and power button | the touch chip is read when it signals a finger, and five times a second otherwise; each reading takes about 2 ms (the official speed of its bus is 100 kHz). If its signal is seen not to work it is read every 30 ms, as before. The power button is read every 25 ms |

## Instructions to enlarge and fill a picture

Counted in QEMU with real pictures of the games, thousands, one core. They are not times: they say nothing about the memories.

| Picture | 0.39.0 | 0.40.0, all of it | 0.40.0, what changed | Part of the panel sent |
|---|---|---|---|---|
| Tiny Planet | 7114 | 2205 | 1246 | 29% |
| Moon Lander | 7094 | 1944 | 1445 | 26% |
| Snake | 7094 | 1961 | 1122 | 23% |
| Menu | 7127 | 2380 | 864 | 16% |
| Gone Fishing | 7133 | 2413 | 1233 | 29% |
| Ski Slalom | 7132 | 2418 | 1268 | 28% |
| The same picture again | 7114 | | 410 | 0% |

## Checks

- The result of the changes alone is equal to the whole picture, pixel by pixel: `tests/round_screen_test.cpp`, with random changes and
  the four rotations. The same comparison, added for a while to
  the simulator, on thousands of pictures of the menu and of three motion games with the sanitizers: all equal.
- The firmware starts in QEMU with the program in PSRAM, up to the first request to the hardware. QEMU starts with the floating point
  unit off, unlike the device: the global constructor of `water.cpp` stops there, with this option and without, until the debugger
  writes 1 in `cpenable`.

## What it costs

- About 2.8 MB of the 8 MB of PSRAM hold the program: 5.4 MB are left at startup, 5.1 after the canvas. The longest memo, 5 minutes,
  needs 3.3 MB and 1 MB of reserve.
- The startup is longer by the time of the copy: to measure.
- Two different contents of a part with the same number would leave the old one on the panel, until it changes again: one case in two
  thousand million.

## For those who update

`sdkconfig.defaults` has changed: delete `.pio` and `sdkconfig.capitano` (`build` and `sdkconfig` with idf.py). An `#error` is a
reminder. Same partitions, same data.

## To try on the device

| # | Test | If it fails |
|---|---|---|
| 1 | It starts, and how long it takes | `CONFIG_SPIRAM_XIP_FROM_PSRAM` |
| 2 | Settings, Check-up after a few games: frames per second, and below them "Draw N, display M of K ms": a picture in the canvas and its way to the panel | if Display is the smaller part, what is left is drawing |
| 3 | Menu and dashboard: no pieces of the page before, also after the display was off, after five minutes in the dark and with the picture turned | `Shown` and `LcdShown.forget()` |
| 4 | Buttons: a press is never counted twice | `DebounceMs` in `hal_button.cpp` |
| 5 | Touch: the first tap after a while without touching, and swipes | `RarePollMs` in `hal_touch.cpp` |
| 6 | Voice Memos: a recording of 5 minutes | PSRAM |
| 7 | Standby and waking, Bluetooth, an update | the program in PSRAM |

## If it were not enough

- Draw a picture while the one before is being sent: a second canvas in PSRAM, and the apps that draw only a part need a copy.
- `CONFIG_ESP32S3_INSTRUCTION_CACHE_32KB`: 16 KB less of internal memory, that Bluetooth and Wi-Fi need.
