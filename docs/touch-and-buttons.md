# Touch that follows the finger, buttons in the games 0.42.0

Requested by the user after trying 0.41.x on the device. Status: compiled and seen in the simulator, to be tried on the device.
Screenshots in `docs/ui/touch/`.

| Request | What changed |
|---|---|
| Moon Lander and Meteor Field with one of the two buttons: tapping the glass is uncomfortable | the yellow or the blue button, held, flies and fires; the glass still does it, anywhere. The same in Gone Fishing, to reel in. Both buttons together for 0.3 s pause |
| "Tap to play" instead of "OK to play", there is no OK key | all the texts: "Tap to ...", "Hold ...". The middle of the touch guide, of Quick Keys and of Sequence is "TAP". Only real data still say OK: the key of a remote control, the answer of a service |
| Remove Sand Art and Beat Tap | removed, with icons and tests. Trophies counts 20 games; the order of the daily challenges changes. A favorite or a shortcut that named them is ignored. The record of Beat Tap stays in the memory, unused |
| Scrolling with the finger is not smooth nor quick, in Settings and in every menu; with the buttons it is | below |
| A clock in the style of the Swiss railway stations in Watch | Station, the fourth face |

## Scrolling

Until 0.41.1 a swipe was only turned into presses of a button: nothing moved for the first 32 pixels, then one row, then nothing for
90 more pixels; and a finger that rested for 0.1 s before moving was already a press of OK.

Now what is on the screen moves with the finger. `Hal::takeDrag(axis)`, asked at each picture by who scrolls, gives the movement along
that axis, which is then not a button any more; the other direction still turns pages.

- **Lists and Settings** (`common/list_view`, `menu_view`, `common/text_view`): the page stays under the finger after 10 pixels, goes on
  when it is thrown, slows down, and comes back from beyond its ends. A finger stops it, and that is not a press. The selector goes from
  the first to the last row together with the page: what is selected is always in sight, and a tap in the middle opens it.
- **Menu and folders**: the icons follow the finger under a selector that stays in the middle, and the name changes at once. A throw goes to
  the next icon at least; pulling beyond an end goes around to the other one.
- On these screens a finger becomes a long press after 0.22 s instead of 0.1; a short tap counts on release, as before.
- While a value of Settings is being changed a swipe still changes it.
- Elsewhere (dashboard, faces, pages, letters) a swipe is still a press of a button: it starts after 24 pixels instead of 32, and takes
  less time.

`common/touch_scroll/touch_scroll.h` has no dependency on the hardware: `tests/touch_scroll_test.cpp`. A new list that scrolls by itself
should use it.

## A more precise finger, 0.45.0

Reported by the user: "the touch screen is not very precise, above all in games such as Sea Battle". Status: compiled and seen in the
simulator, that has neither the touch chip nor its bus.

- **The place is where the finger settled**, not the first contact: the middle of the readings of the last 0.1 s, without the first 25 ms and the
  last 20 (`TouchKeys::settled()`). It holds for every button and for `Hal::takeTap()`, which now answers when the finger leaves.
- **Where the place counts** (Sea Battle, Defuse, Liar's Dice, "Leave the game?") a finger can slide for 60 pixels, 5.7 mm, and still be a press:
  they were 24. Everywhere else nothing changes, lists scroll as quickly as before.
- **A finger that looks for its place:** `Hal::useTapArea(area, true)`, then `Hal::finger()` at each step tells where it is now.
- **Read by its own task** (`hal_touch.cpp`, on the other core): every 10 ms with a finger on the glass, also while a picture is drawn. Before, once for
  each picture: 2 or 3 readings in a short tap. Without a finger it waits for the signal of the chip, and looks every 30 or 200 ms.
  `TouchSamples` keeps the readings until the next picture. `touchSetAsleep()` waits for the end of a reading: after it the bus is silent and the
  processor can sleep. Without memory for the task the chip is read as before.
- **In standby only the buttons wake the device**: with the display dim, under the screensaver, with Always On and with the display off the touch screen does
  nothing (`Hal::lockTouch()`), also with Pocket Lock off. A finger that is already there when the display wakes does not count until it leaves. Alarms
  and timers that ring light the display, and a finger stops them as before.

| # | Test | If it fails |
|---|---|---|
| 1 | Sea Battle: aim at ten squares, also in the corners | `LandMs`, `LiftMs`, `SettleMs` in `touch_keys.h`; `Stay` in `sea_game.cpp` |
| 2 | Defuse and Liar's Dice: each touch is the right one | `AreaSwipeStart` |
| 3 | Lists and menus are as quick as before | `SwipeStart`, `DragStart` |
| 4 | Screensaver, dim display, Always On: touch and swipe for a while, then the buttons | nothing, then it wakes |
| 5 | Display off for 1 and for 10 minutes, then the buttons: the touch screen answers at once | `touchSetAsleep()` |
| 6 | A night in standby: battery as before | the task must be still: `look()` with `Step::Off` |
| 7 | An alarm under the screensaver and with the display off: a finger stops it | `screen_off::stayOn()` |

## Station

White dial, black bars, a red hand with a disc. As in the stations the red hand goes around in 58.5 seconds and waits at the top; then
the minute hand moves all at once. It is drawn 20 times a second in the app; as a screensaver once a second. No name nor logo of
the clocks it is inspired by. A white dial uses more current than the black faces: on this display each lit pixel does.

## To try on the device

| # | Test | If it fails |
|---|---|---|
| 1 | Settings and BLE Finder: drag slowly, throw, stop with a finger | `DragStart` in `touch_keys.h`, `SlowDownSeconds` in `touch_scroll.h` |
| 2 | Tap a row after scrolling: the selected one opens, and nothing opens by itself while scrolling | `DragDecideMs`, `CaughtSpeed` |
| 3 | Menu: drag, throw, pull beyond the first icon; hold on an app for Favorites | `ThrowSeconds`, `LoopDistance` in `view.cpp` |
| 4 | Moon Lander and Meteor Field with each button, and passing from one to the other without a pause | `PauseBothMs` |
| 5 | Frames per second of Sky Glider and Paper Pilot | `docs/speed.md` |
| 6 | Watch, Station: the red hand is smooth and waits for the minute | `SmoothMs` in `app_watch.cpp` |
