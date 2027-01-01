# Capitano for StopWatch

**A complete alternative firmware for the [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch) (C152)**: a watch with alarms and
weather, a pocket remote, a small Wi-Fi and Bluetooth laboratory, tools for sound and light, and more than thirty games, ten of them for
two devices.

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/dashboard.png" width="180" alt="Dashboard"><br>Dashboard</td>
    <td align="center" width="25%"><img src="docs/ui/home/watch.png" width="180" alt="Watch"><br>Watch</td>
    <td align="center" width="25%"><img src="docs/ui/home/menu.png" width="180" alt="Menu"><br>Menu</td>
    <td align="center" width="25%"><img src="docs/ui/home/tiny_planet.png" width="180" alt="Tiny Planet"><br>Tiny Planet</td>
  </tr>
</table>

- **Made for the round OLED.** Everything reaches the edge of the glass, on a true black background that saves light and battery.
- **Fingers, buttons and movement.** Lists follow the finger, the yellow and blue buttons do the same work without looking, and most
  games are played by tilting the device.
- **Yours.** Choose the tiles of the dashboard, the favorite apps and what the buttons open when they are held.
- **No account.** Almost everything works without a network. The Assistant is optional and uses your own key.

[What is inside](#what-is-inside) · [Install](#install) · [Simulator](#simulator) · [Documents](#documents)

## Status

The firmware runs on a real StopWatch. Many functions, above all the newest ones, were only **compiled and seen in the simulator**:
what is still to be tried is in [docs/stopwatch.md](docs/stopwatch.md) and in the document of each function. The pictures of this page come from the simulator, with invented data.

## What is inside

### Daily

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/weather.png" width="180" alt="Weather"><br>Weather</td>
    <td align="center" width="25%"><img src="docs/ui/home/alarm.png" width="180" alt="Alarm & Timer"><br>Alarm & Timer</td>
    <td align="center" width="25%"><img src="docs/ui/home/digital_watch.png" width="180" alt="Watch"><br>Watch</td>
    <td align="center" width="25%"><img src="docs/ui/home/night_clock.png" width="180" alt="Night Clock"><br>Night Clock</td>
  </tr>
</table>

| App | What it does |
|---|---|
| Weather | now and the next days, from Open-Meteo |
| Alarm & Timer | five alarms and five timers, a gentle waking up, alarms to stop by shaking; the alarm can turn the device on |
| Assistant | hold and speak: notes, lists, alarms and answers with Gemini, with your own key ([details](docs/ai-assistant.md)) |
| Lists | shopping, things to do and notes, also written from the phone |
| Pomodoro | flip the device to start |
| Watch, Night Clock | several faces, and the time can stay always on; red digits for the night |
| Voice Memos | long recordings; Quick Notes, in the menu, is for the short ones, with reminders |
| QR Codes | guest Wi-Fi, contact, link |

### Control

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/control.png" width="180" alt="Control"><br>Control</td>
    <td align="center" width="25%"><img src="docs/ui/home/ble_remote.png" width="180" alt="BLE Remote"><br>BLE Remote</td>
    <td align="center" width="25%"><img src="docs/ui/home/remotes.png" width="180" alt="Remotes *"><br>Remotes *</td>
    <td align="center" width="25%"><img src="docs/ui/home/quick_keys.png" width="180" alt="Quick Keys *"><br>Quick Keys *</td>
  </tr>
</table>

| App | What it does |
|---|---|
| BLE Remote | music, volume, slides and camera of a phone or a computer |
| Remotes * | one remote for each appliance, macros, import and export of Flipper Zero `.ir` files |
| Quick Keys * | three infrared keys always ready |
| Universal Remote * | tries the known codes until the appliance answers |
| IR Copy, IR Analyzer * | learn a signal, or read its protocol |

\* With the optional infrared [Unit IR](docs/stopwatch.md#infrared) on the port: the StopWatch has no infrared. Without it these apps are
not in the menu.

### Lab

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/wifi_scan.png" width="180" alt="Wi-Fi Scan"><br>Wi-Fi Scan</td>
    <td align="center" width="25%"><img src="docs/ui/home/wifi_channels.png" width="180" alt="Wi-Fi Channels"><br>Wi-Fi Channels</td>
    <td align="center" width="25%"><img src="docs/ui/home/lan_devices.png" width="180" alt="LAN Devices"><br>LAN Devices</td>
    <td align="center" width="25%"><img src="docs/ui/home/ble_finder.png" width="180" alt="BLE Finder"><br>BLE Finder</td>
  </tr>
</table>

| App | What it does |
|---|---|
| Wi-Fi Scan, Signal, Channels | networks nearby, strength in the last minute, the quietest channel |
| Wi-Fi Guard | tells about disconnection attacks and about new access points with a known name |
| LAN Devices, LAN Ports | who is on your network, and which services a device offers |
| BLE Scan, BLE Finder | Bluetooth devices nearby, and one of them by getting closer |
| BLE Trackers, Beacon Reader | trackers that may be following you, and what the beacons transmit |

The Lab **looks and does not attack**: no deauthentication, no fake access points, no capture of traffic. The two LAN apps work only on the
network you are connected to, and ask for a confirmation first.

### Tools

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/stopwatch.png" width="180" alt="Stopwatch"><br>Stopwatch</td>
    <td align="center" width="25%"><img src="docs/ui/home/tuner.png" width="180" alt="Tuner"><br>Tuner</td>
    <td align="center" width="25%"><img src="docs/ui/home/spectrum.png" width="180" alt="Spectrum"><br>Spectrum</td>
    <td align="center" width="25%"><img src="docs/ui/home/sound_maker.png" width="180" alt="Sound Maker"><br>Sound Maker</td>
  </tr>
</table>

| App | What it does |
|---|---|
| Light | the display as a lamp |
| Stopwatch | with laps |
| Bubble Level | level and protractor |
| Motion Guard | a siren if somebody moves the device |
| Tuner, Spectrum, Noise | notes, frequencies and relative level from the microphone |
| Sound Maker | tones, ultrasound, noises and sounds to sleep |

### Games

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/safe_cracker.png" width="180" alt="Safe Cracker"><br>Safe Cracker</td>
    <td align="center" width="25%"><img src="docs/ui/home/moon_lander.png" width="180" alt="Moon Lander"><br>Moon Lander</td>
    <td align="center" width="25%"><img src="docs/ui/home/sky_glider.png" width="180" alt="Sky Glider"><br>Sky Glider</td>
    <td align="center" width="25%"><img src="docs/ui/home/gone_fishing.png" width="180" alt="Gone Fishing"><br>Gone Fishing</td>
  </tr>
</table>

| Folder | Games |
|---|---|
| Motion | Tiny Planet, Deep Dive, Gone Fishing, Moon Lander, Ski Slalom, Meteor Field, Safe Cracker, Gyro Pong, Lighthouse, Tea Time, Marble Maze |
| Flying | Flight School, Paper Pilot, Sky Glider, Mail Plane, Final Approach |
| Classics | Snake, Bricks, 2048, Sequence, Reflex, Dice, Your Turn |
| Two Players | Duel, Sea Battle, Liar's Dice, Ring Pong, Sumo, Tug of Worlds, Safe Heist, Defuse, Blind Pilot, Pet Visit |

There are also Pet, a small creature to raise, a Daily Challenge that is the same for everybody, and Trophies.

#### For two

<table>
  <tr>
    <td align="center" width="25%"><img src="docs/ui/home/sea_battle.png" width="180" alt="Sea Battle"><br>Sea Battle</td>
    <td align="center" width="25%"><img src="docs/ui/home/sumo.png" width="180" alt="Sumo"><br>Sumo</td>
    <td align="center" width="25%"><img src="docs/ui/home/defuse.png" width="180" alt="Defuse"><br>Defuse</td>
    <td align="center" width="25%"><img src="docs/ui/home/blind_pilot.png" width="180" alt="Blind Pilot"><br>Blind Pilot</td>
  </tr>
</table>

Two devices find each other by radio, **without Wi-Fi and without a phone**. Some games are one against the other; in Safe Heist,
Defuse and Blind Pilot you play together and talk. They work between two StopWatch, and most of them also with a Chain Captain with Capitano:
[docs/two-player-games.md](docs/two-player-games.md).

### And around them

- **Dashboard** with the time and up to six tiles, **Favorites**, and **shortcuts** by holding a button.
- **Screensavers**: an aquarium with water that moves with the device, a snow globe; the time always on, if you want it.
- **Settings** for display, sound, vibration, networks and battery, with a Check-up page that tells how the device is.
- **Updates** by Wi-Fi: signed, with the possibility to go back to the version before. No release is published yet: for now install with the cable.

## How it is used

| | |
|---|---|
| Tap in the middle | confirm |
| Yellow and blue button, or the sides of the screen | back and forward |
| Swipe | scroll |
| Hold on an app in the menu | add it to Favorites |
| Power button | once: home; twice: turn off |

## Install

> Make a [backup](docs/restore.md) first: the first installation loses the data of the original firmware. Only the backup brings them back.

With [PlatformIO](https://platformio.org/), Python 3.10 to 3.14 and the device connected with USB-C:

```bash
git clone https://github.com/mirtill000/stop-watch.git
cd stop-watch
python3 ./fetch_repos.py
pio run
pio run -t upload
```

If the port is not found, hold the power button until the green light blinks, release it, and repeat the last command.
After a `git pull`, delete the folder `.pio` before building.

With [ESP-IDF v5.5.5](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/index.html) instead: `python3 ./fetch_repos.py && idf.py build flash`.

Never erase the whole flash and never write the eFuses.

## Simulator

The whole interface runs on a computer, without the device. Two simulators can even play together: [simu/README.md](simu/README.md).

```bash
(cd simu && python3 ./fetch_repos.py)
cmake -S simu -B simu/build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build simu/build
```

## Documents

| | |
|---|---|
| The StopWatch: hardware, differences, tests | [stopwatch.md](docs/stopwatch.md) |
| Display, touch and speed | [oled.md](docs/oled.md), [touch-and-buttons.md](docs/touch-and-buttons.md), [speed.md](docs/speed.md) |
| Menu, startup and screensavers | [system.md](docs/system.md) |
| Alarms, battery, settings | [alarm.md](docs/alarm.md), [battery.md](docs/battery.md), [settings.md](docs/settings.md) |
| Games | [motion-games.md](docs/motion-games.md), [two-player-games.md](docs/two-player-games.md) |
| Remotes | [remotes.md](docs/remotes.md), [universal.md](docs/universal.md) |
| Updates, backup and restore | [update.md](docs/update.md), [restore.md](docs/restore.md) |

## Origin and license

Capitano was born as an extension of the firmware of the M5Stack Chain Captain (C160), the
[M5Chain-Captain-UserDemo](https://github.com/m5stack/M5Chain-Captain-UserDemo) by M5Stack, of which it keeps the style. This is an independent
project, not an official one of M5Stack. License: [MIT](LICENSE).
