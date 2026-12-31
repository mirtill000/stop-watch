# Capitano on the M5Stack StopWatch

Port of Capitano 0.37.0, made for the Chain Captain (C160), to the [StopWatch](https://docs.m5stack.com/en/core/StopWatch)
(C152). Status: **the first version starts on a device** (two photos of the user: Aquarium and Tiny Planet). Since 0.38.0 the apps draw
on the whole glass: **compiled and seen in the simulator**, its speed on the device is not known.

The pins and the commands of the chips come from the official sources, never from guesses: M5StopWatch-UserDemo,
M5StopWatch-PowerDemo, M5GFX, M5Unified, and the libraries M5IOE1 and M5PM1.

## What is different

| | Chain Captain | StopWatch | In Capitano |
|---|---|---|---|
| Display | 240x240, square | 466x466 AMOLED, round | the apps draw on the whole glass: see below |
| OK | button | none | the middle of the touch screen |
| PREV, NEXT | buttons | yellow (G2) and blue (G1) buttons | also the left and right part of the touch screen |
| Home | red button | power button | one press; two presses turn off |
| Infrared | built in | none | optional Unit IR (U002) on the port |
| Color LED | yes | none | Light uses the display; Motion Guard vibrates |
| Motor | none | yes | alarms, timers, Motion Guard; Settings, Sound, Vibration |
| Battery | 800 mAh | 450 mAh | expect a shorter life than in `battery.md` |

Clock, motion sensor, codec, power chip, 16 MB of flash and 8 MB of PSRAM are of the same kind.

## Round display

The first version enlarged the 240x240 square of the Captain and filled the rest with the colors of its edges: the square was still
visible. Since 0.38.0 there is no square:

- The canvas is still 240x240 for whoever places texts and buttons, but it has a **margin of 50 pixels** on each side, that can be
  drawn too: coordinates go from -50 to 289. The glass is the circle of radius 169 around (120, 120): `common/gfx/glass.h`.
- What must be read stays between 0 and 239; backgrounds, landscapes, moving things and rows of the lists reach the glass.
- M5GFX does not have margins: `patches/M5GFX-margin.patch`, applied by `fetch_repos.py`. Code that writes in the buffer by itself
  must use `gfx::CanvasPixels` (`common/gfx/canvas_pixels.h`), never `y * canvas.width()`.
- `main/hal/round_screen.cpp`, without hardware, tested in `tests/round_screen_test.cpp`, enlarges the 340x340 pixels to the 466 of the
  panel. `hal_display.cpp` does it in strips, on two cores, while the one before is being sent. Since 0.40.0 only what changed is
  enlarged and sent: `docs/speed.md`.
- The canvas is in PSRAM, with a data cache of 64 KB.

Some games changed with it, because the field is larger: Meteor Field, Ski Slalom, Gyro Pong, Snake (a round board of 16-pixel cells)
and Bricks (the ball bounces on the edge of the glass). Their old records are kept, but were made on a smaller
field. Marble Maze and 2048 stay square, slightly larger.

## Touch

`main/hal/touch_keys.h`, tested in `tests/touch_keys_test.cpp`: the finger becomes one of the three buttons, so every app works.

- Left part: PREV. Middle: OK. Right: NEXT. They can be held, as for the lists and the macros.
- A swipe to the left or up is NEXT, to the right or down is PREV; a long one turns more pages. Since 0.42.0 lists, texts, Settings and the
  menu follow the finger instead: `docs/touch-and-buttons.md`.
- A press counts after 0.1 s without movement, because it could be a swipe. While a game is played it counts at once, without swipes.
- With the display off the touch screen has no current: only the two buttons and the power button wake the device. So the shortcut
  of OK held works with the display on, not in standby.
- The page Touch Guide explains this at the first start, and again from Settings, Home & Buttons.

A game may want the place of the finger instead: `Hal::useTapArea()` takes a part of the canvas away from the buttons and
`Hal::takeTap()` tells where it was pressed, in the coordinates of the canvas (Sea Battle).

## Two devices

Five games with another Capitano, StopWatch or Chain Captain, by radio: `docs/two-player-games.md`, with their tests.

## Infrared

Remotes, Quick Keys, Universal, IR Copy and IR Analyzer need the Unit IR on the port. Turn on Settings, Device check, Infrared Unit, then
restart: only then are they in the menu. The unit uses the two pins of the port, so I2C Scan is off meanwhile.
The unit sends from G10 and receives on G11.

## Updates

The project is named `Capitano-StopWatch` and looks for releases in `mirtill000/stop-watch`. The firmware of the Captain is refused, and
that of the StopWatch is refused by a Captain, also with the same signing key.

## First flash

The original firmware keeps its data elsewhere: they are lost. Make the backup first (`docs/restore.md`), it brings everything back.

```bash
python3 tools/backup_flash.py --port PORT
python3 ./fetch_repos.py && pio run -t upload
```

From the first version to 0.38.0, delete `.pio` and `sdkconfig.capitano` before: the settings of the cache have changed.

If the port does not appear, hold the power button with the USB cable connected until the green light blinks, then release it, as in the guide of M5Stack.

## To try on the device

Only the picture of row 1 is known, from the photos. In this order, because each needs the ones before:

| # | Test | If it fails |
|---|---|---|
| 1 | The picture appears, centered, with right colors, without stripes | `Co5300Panel` in `hal_display.cpp`; try 40 MHz in `LcdWriteFrequencyHz` |
| 2 | Yellow is PREV, blue is NEXT, the power button is Home | pins in `hal_button.cpp` |
| 3 | The guide closes with OK; the zones are where they are drawn; swipes turn the pages | the log says `HAL-TOUCH: CST820` or `CST9217` |
| 4 | Touch works again after the display was off, for 1 and for 10 minutes | `touchSetAsleep()` |
| 5 | Sounds, volume, no noise at the start; a voice memo is loud enough | amplifier and `RecorderInputGainDb` in `hal_audio.cpp` |
| 6 | Settings, Device check, Motor Test; a timer rings and vibrates | `hal_vibration.cpp` |
| 7 | Motion Test: Tilt and Turn go the right way | axes in `hal_imu.cpp` |
| 8 | The clock is right after turning off and on | `ldoSetPowerHold()` |
| 9 | An alarm turns the device on from off | limits in `docs/alarm.md` |
| 10 | Charging is shown with the cable | `ChargeStatusPin` in `hal_power.cpp` |
| 11 | fps of a motion game and time of the display, in Settings, Check-up | `docs/speed.md` |
| 12 | Free memory in Check-up after BLE Scan and Wi-Fi Scan | `docs/size.md` |
| 13 | A night in standby: Settings, Battery, last standby | `hal_rest.cpp` |
| 14 | With a Unit IR: copy and send a signal | `hal_ir.cpp` |
