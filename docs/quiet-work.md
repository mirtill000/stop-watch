# Nothing stops a game, and less work while searching: 0.48.0

Chosen by the user among the improvements of the Captain 0.43.0, each one checked on this hardware before. Status: compiled, tested with
logic tests and seen in the simulator (`docs/ui/quiet-work/`), where the power chip, the pin expander and the motor do not exist. **Not tried on the device.**

## Short messages on the bus

The libraries of the power chip (M5PM1) and of the pin expander (M5IOE1) try a lost message again after 50 ms: one or two pictures of a
game. Both share the bus with touch, motion sensor and clock.

| What | How often | Now |
|---|---|---|
| Red button, register 0x48 of the power chip | every 25 ms | 5 ms at most; a lost message leaves the button as it was |
| Source of the current (0x04) | at each cycle of the standby | the same; unknown only after four lost in a row |
| Voltage of the battery (0x22) and charge (pin 2, register 0x12) | dashboard, Check-up | the same |
| Motor, PWM 1 of the pin expander | at each vibration, also in the middle of a game | two tries of 5 ms, and what was written is read back |

- They use a second handle of the same chip: `quick_pmic` and `quick_ioe` in `main/hal/hal_power.cpp`. Everything rare, and the setup, stays with the
  libraries.
- **Reading the state of the red button makes the chip forget that it was pressed.** `readPowerButton()` keeps the press, and
  `takePowerButtonPress()` gives it to the standby. Never read that register with the library: the press would stay in its own memory.
- The chips that sleep are woken as before, by `pmic()` and `ioe()`.

## Thirty pictures a second while searching

`common::FrameLimit` (`common/frame_limit`). Where only a dot or a ring goes on by itself a picture is made every 33 ms; what changes, or
moves after a press, is drawn at once.

| Screen, in the simulator | Pictures in a second before | Now |
|---|---|---|
| Wi-Fi Scan, BLE Scan, BLE Trackers, Beacon Reader, Wi-Fi Guard, BLE Remote: lists and details | 660-750 | 31, all of them while the selector moves |
| BLE Finder | 680-730 | 31 |

The same limit is in LAN Devices, in the explanation of Beacon Reader, in Assistant while it listens and waits, and in Remotes while it waits for a
signal. The numbers of the simulator, that has no panel to wait for, only tell how much work is left out.

## Transparent rectangles

`smooth::fillRectAlpha()`, compared with the library on 48000 random rectangles, with few and many pixels and both orders of the bytes: the same pixels.

| With all the pixels | Library | Now |
|---|---|---|
| A pixel | 0.13 us | 0.10 us |
| A row | 1.3 us | 0.30 us |
| An area | 29-45 us | 5-7 us |

**A fault of ours, found on the way:** the library draws only the first row of an area that begins above the row 0, that is in the margin of the round
glass. Since 0.38.0 the fade at the opening of Settings, Quick Notes and Level was not seen for this reason: it is there again, as in the original firmware.

## Pet

The leaf of the berry is green again: its color was a number with a sign, that the library reads as 16 bits.

## To try on the device

| # | Test | What should happen |
|---|---|---|
| 1 | Red button in the menu, in an app, in a game, and quick short presses | always felt, never twice |
| 2 | Red button with the display off, and after more than five minutes in the dark; also with Pocket Lock | it wakes as before |
| 3 | Dashboard with the cable in, out and in again | level and charge change within a few seconds, without jumps |
| 4 | Vibration in the games, long ones in Alarm too | it always stops, and the games do not stutter |
| 5 | Wi-Fi Scan, BLE Scan, BLE Finder: scroll with the finger and with the buttons while it searches | as smooth as before |
| 6 | Opening Settings, Quick Notes and Level | a soft fade |
| 7 | A night on battery | the alarm rings, and the consumption is not higher |
