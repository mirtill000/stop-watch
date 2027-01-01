# The OLED display, version 0.41.0

Requested by the user after the speed of 0.40.0: six proposals, O1 to O6. Status: compiled, tested with logic tests and seen in the
simulator (`docs/ui/oled/`). **Not tried on the device**: colors, light, smoothness and consumption can only be judged there.

| Code | What | Where to change it |
|---|---|---|
| O1 | Full sharpness: texts, icons and shapes with all the 466x466 pixels of the panel | Settings, Display, Full Sharpness (at first on) |
| O2 | Black theme: where there is nothing the pixels are off | Settings, Display, Theme: Black (at first) or Pastel |
| O3 | Watch: three faces on the whole glass | Daily, Watch; as a screensaver in Settings, Standby |
| O4 | Always On: the time in thin digits when the display would turn off | Settings, Standby, Always On: Off (at first), On charge, Always |
| O5 | Protection of the panel | always |
| O6 | Edge Light: a ring of light on the edge of the glass | Settings, Display, Edge Light (at first on) |

## Full sharpness

- Before, everything was drawn on 340x340 pixels and enlarged. Now dashboard, menus, Settings and the apps with texts are drawn with
  466x466 and copied as they are. The coordinates of the apps do not change: `gfx::Canvas` multiplies them by 11/8.
- Since 0.46.0 the ten games for two and Deep Dive use all the pixels too: below. The other games stay at 340x340, with their own
  colors: they draw all the time and need the speed. So do the screensavers, except Watch.
  Pet, Daily Challenge and Trophies are in Games, so they are as before.
- The pixels to draw are 1.9 times as many. If the menu is less smooth than with 0.40.0, Full Sharpness can be turned off.
- Fonts and icons have a second version, `*_sharp`, made by `generate_assets.py` for the assets with `"sharp": true`.

### The games for two and Deep Dive, 0.46.0

Reported by the user: "some of the new games look stretched to me". Nothing was wider than high: everything was drawn on 340x340 pixels
and enlarged 1.41 times, so texts, thin lines and edges were soft. Only Defuse had the pixels of the panel. Status: compiled and seen
in the simulator. Before and after: `docs/ui/two-players/sharp_before_after.png`.

- All ten games for two, Deep Dive, and their titles and instructions are drawn with 466x466 pixels. Full Sharpness off turns this off too.
- **If it is too slow it gives up by itself**: when more than half of 60 pictures take 34 ms or more, that game goes back to fewer pixels
  while it is played, until the device starts again (`frame_log::Sharpness`). The log says "slow: fewer pixels".
- `gfx::fillDiscs()` writes whole rows, two pixels at a time: a third of the time. Small circles skip the corners of their square: a third less.
  The same pixels as before in 24000 random pictures. `gfx::fillBand()` takes the place of `fillArc` in Ring Pong.
- Time to draw in the simulator, with the same load: Sumo and Tug of Worlds 250 us, Ring Pong 270, Gyro Pong, that makes 37 pictures a
  second on the device, 250; Safe Heist 400, the slowest. An estimate, **not a measurement of the device**.
- What is drawn once and copied at each picture is a `motion_game::Layer`: it follows the density of the canvas.
- The instructions of every game show a round StopWatch with its two buttons, and no longer the square Captain. While searching, the other
  device is square only if it is a Captain.

## Black theme

- The dashboard, the menus and Settings have their own black colors. In the other apps the colors are changed while they are drawn
  (`common/gfx/dark_colors.h`): the background becomes black, the cards dark, the texts light, and the other colors keep their hue. A
  text that could not be read on its button becomes black or white.
- Pictures, the sky of Weather and QR codes keep their colors: a QR code on black would not be read by every phone.
- An alarm that rings keeps its light background, because it also gives light. A timer is on black.
- With Pastel and Full Sharpness off the screens are those of 0.40.1.

## Watch

Since 0.42.0 there is a fourth face, Station, on white: `docs/touch-and-buttons.md`.

- PREV and NEXT change the face, and the choice is kept: Analog, Digital (the seconds go around the glass) and Rings.
- Rings, from the outside: hours, battery, the next alarm (fills up in its last twelve hours) and the timer that ends first. The
  last two are there only when there is something to show.
- The standby has it too, as the screensaver Watch, with the same face.

## Always On

- When the display would turn off the panel stays on, at its lowest light, with the time and nothing else. The digits change once
  a minute and move far enough not to use the same pixels.
- For the rest of the program the display is off: apps close, buttons and Pocket Lock work as in any other standby.
- On battery it stops at 10% of charge. Without a time it shows nothing.
- **What it costs:** the panel never sleeps and the deep rest of 0.32.0 never comes. The current was not measured, so it is off at
  first: "On charge" costs nothing to the battery. The light sleep of the processor with the panel on was never tried on a device.

## Protection

- The sharp screens move by a pixel each minute, around a square of 6 pixels (`common/look/pixel_shift.h`). The new place is taken
  when a screen is drawn again from the start, so a picture never breaks in two. Games are not moved: their picture already does.
- Without buttons, on battery, the light goes down to a half as before, and then the display turns off.

## Edge light

In order of importance, one at a time:

| When | Ring |
|---|---|
| An alarm or a timer rings | red, pulses |
| A game ends | light blue; gold for a medal, a lesson or the daily challenge |
| The volume changes | blue, as long as the volume, 1.5 s |
| The charger is connected | green, up to the level of the battery, 5 s |
| A timer runs | orange, what is left; not over the games |

It is painted on the strips that go to the panel (`hal/round_screen`), so no app has to know about it and its pictures are not
changed. Only the parts of the ring that change are sent.

## Checks

- `tests/look_test.cpp`: over 5000 colors, that can be read on black; coordinates; movement. `tests/round_screen_test.cpp`: the ring at
  each rotation and with both canvases, sent in parts, is the same as the whole one.
- With Pastel and without Full Sharpness dashboard, menus, Settings and Tiny Planet are the same as 0.40.1, pixel by pixel.
- Random buttons for 50 seconds in six places with AddressSanitizer, also with Always On: no errors.

## To try on the device

1. Menu and Settings: as smooth as before? Then the same with Full Sharpness off.
2. Texts and icons sharp; black that cannot be told from the edge of the glass; colors that are too strong or too weak.
3. Edge Light: a timer of a minute, the volume, the charger connected, the end of a game. Nothing must stay on the edge afterwards.
4. Watch: the three faces, then as a screensaver.
5. Always On, On charge: wait for Screen Off, look at the light in the dark, wake it with two presses. The app must come back whole.
6. Always On, Always, for a night on battery: Settings, Battery, Last standby, and the same night with Off.
7. The fps of the games in Check-up: they should be those of 0.40.0.

## For those who update

There are new source files: `rm -rf .pio` before `pio run`. `sdkconfig.defaults` and the partitions do not change.
