# Capitano for StopWatch

**An extended firmware for the M5Stack StopWatch: about 70 apps and games for a round OLED display, moved by fingers, buttons and tilting.**

Capitano turns the [StopWatch](https://docs.m5stack.com/en/core/StopWatch) (C152) into a watch with alarms and weather, a remote control, a laboratory for wireless
networks, a box of tools and a pocket console, also for two. It comes from [Capitano for the Chain Captain](https://github.com/mirtill000/cap-chain), which
grew from the [user demo by M5Stack](https://github.com/m5stack/M5Chain-Captain-UserDemo), and keeps its friendly style. No account.

![The dashboard, the watch, the menu, and the Aquarium and Snow Globe screensavers](docs/ui/readme/home.png)

> This is a personal project, not an official firmware of M5Stack. The pictures come from the simulator, with sample data. Not everything has been tried on the
> real device yet: see [Status](#status).

[Features](#features) · [Buttons and touch](#buttons-and-touch) · [Hardware](#hardware) · [Install](#install) · [Simulator](#simulator) · [Documents](#documents) · [License](#license)

## Features

### Made for the StopWatch

- **The whole round glass**: no square in the middle. True black behind the apps, colors on the games, and a ring of light on the edge for what matters.
- **Touch**: lists and menus follow the finger. The yellow and blue buttons do the same without looking.
- **Vibration** for alarms, timers and games.
- **Watch** with several faces, and the time always on if you want it.

### Dashboard and screensavers

- Time, weather, pet, next alarm and the apps of your choice, as tiles on the first screen.
- Favorites, and shortcuts: hold a button to open an app.
- **Aquarium**: real waves that answer to the motion sensor, fish that flee when shaken, and the light of the time of day. Then **Snow Globe** and others.

### Daily

![Weather, Alarm & Timer, Assistant, Lists and Night Clock](docs/ui/readme/daily.png)

| App | What it does |
|---|---|
| Weather | today and the next days, for the city you choose |
| Alarm & Timer | alarms that turn the device on, gentle or to be shaken off, and timers with a name |
| Assistant | hold and speak: answers, lists, notes, alarms and reminders, with Gemini and your own API key |
| Lists | shopping, things to do and notes, also written from the phone |
| Pomodoro | focus by flipping the device |
| Watch, Night Clock | the faces of the watch, and a dim clock for the night |
| Quick Notes, Voice Memos | quick recordings with reminders, and longer ones |
| QR Codes | guest Wi-Fi, contacts and links to scan with a phone |

### Control

![BLE Remote, Universal Remote, Quick Keys, Remotes and IR Analyzer](docs/ui/readme/control.png)

| App | What it does |
|---|---|
| BLE Remote | music, volume, slides and camera of a phone or a computer |
| Remotes * | copies infrared remotes, gives names to the buttons, runs macros, reads and writes Flipper Zero `.ir` files |
| Quick Keys * | your three most used commands, always ready |
| Universal Remote * | tries the known codes of TVs, audio, projectors, fans, air conditioners and LED lights |
| IR Copy, IR Analyzer * | a quick copier, and the protocol and timings of a signal |

\* The StopWatch has no infrared: these apps need the optional [Unit IR](docs/stopwatch.md#infrared) on the port, and are in the menu only when it is turned on in
Settings.

### Lab

![Wi-Fi Scan, Wi-Fi Guard, LAN Devices, LAN Ports and BLE Trackers](docs/ui/readme/lab.png)

| App | What it does |
|---|---|
| Wi-Fi Scan, Signal, Channels | networks nearby, the strength while you walk, the quietest channel |
| Wi-Fi Guard | warns about disconnection attacks and about unknown access points with the name of your network |
| LAN Devices, LAN Ports | what is connected to your network, what is new, and which services it offers |
| BLE Scan, BLE Finder | Bluetooth devices nearby, and how close you are to one |
| BLE Trackers, Beacon Reader | Find My, Find Hub, SmartTag and Tile trackers around you; what beacons transmit |

The Lab observes and defends. It has no attacks: no deauthentication, no fake access points, no capture of the traffic of others. LAN Devices and LAN Ports work
only on the network you are connected to, and ask for confirmation the first time.

### Tools

![Tuner, Spectrum, Sound Maker, Stopwatch and Bubble Level](docs/ui/readme/tools.png)

| App | What it does |
|---|---|
| Light, Stopwatch | the display as a lamp, with colors and SOS; laps |
| Bubble Level | level and protractor |
| Motion Guard | a siren when somebody moves the device |
| Tuner, Spectrum, Noise | instruments, frequencies and relative loudness, from the microphone |
| Sound Maker | tones with the hertz you want, noises, and sounds to sleep |

### Games

**Motion**: tilt, turn and flick the device. Tiny Planet, Deep Dive, Black Hole, Gone Fishing, Moon Lander, Ski Slalom, Meteor Field, Safe Cracker, Gyro Pong, Lighthouse, Tea Time,
Marble Maze, with a new maze every time and a hard level.

![Tiny Planet, Black Hole, Moon Lander, Safe Cracker and Tea Time](docs/ui/readme/games-motion.png)

**Flying**: Flight School, Paper Pilot, Sky Glider, Mail Plane, Final Approach. In the last four you can race the ghost of your best flight.

![Paper Pilot, Sky Glider, Mail Plane, Final Approach and Flight School](docs/ui/readme/games-flying.png)

**Classics**: Snake, Bricks, 2048, Sequence, Reflex, Dice, and Your Turn for coin, draws, teams and turn clock. Then a **Pet** that grows with your steps, with things to buy for it and three small games, a Daily Challenge and
Trophies.

![Snake, Bricks, 2048, Your Turn and Pet](docs/ui/readme/games-classics.png)

**Two Players**: two devices with Capitano play together directly, without a network. Duel, Sea Battle, Liar's Dice, Ring Pong, Sumo, Spy Code and Tug of Worlds one against the
other; Safe Heist, Defuse, Blind Pilot and Pet Visit together. The other one can also be a Chain Captain with its own Capitano.

![Sea Battle, Sumo, Defuse, Tug of Worlds and Blind Pilot](docs/ui/readme/games-two.png)

### System

- **Settings**: networks, display, sound and vibration, city and time from the network, standby, and a Check-up with memory, speed of the games and crashes.
- **Battery**: panel, processor and radio rest in standby.
- **Updates**: only signed packages are installed, and the previous version comes back if the new one does not start.
- **Privacy**: Wi-Fi is used when an app needs it. The Assistant sends your voice to Gemini only while you hold, after your consent.

## Buttons and touch

| What | What it does |
|---|---|
| Tap in the middle | confirm; held on an app in the menu, adds it to Favorites |
| Yellow and blue button, or the sides of the screen | back and forward |
| Slide the finger | scroll lists and menus |
| Power button | back to the menu, then to the dashboard; two presses turn off |
| Yellow, blue or the middle held on the dashboard | opens Voice Memos, Light or Assistant, or what you choose in Settings |

In standby only the buttons wake the device, never the screen.

## Hardware

M5Stack StopWatch (C152): ESP32-S3, 16 MB of flash, 8 MB of PSRAM, round 466x466 AMOLED touch display, two buttons and the power button, motion sensor, clock, vibration
motor, microphone, speaker, 450 mAh battery.

## Install

There are no ready-made packages yet: the firmware is built from the sources.

> **Before the first installation make a backup** of the 16 MB of flash: [docs/restore.md](docs/restore.md). The data of the original firmware are lost, and only the
> backup brings them back. Never use the erase option: it deletes recordings and settings.

```bash
git clone https://github.com/mirtill000/stop-watch.git
cd stop-watch
python3 ./fetch_repos.py
```

With [PlatformIO](https://platformio.org/) (Python 3.10 to 3.14), via USB-C:

```bash
pio run -t upload
```

With [ESP-IDF v5.5.5](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/index.html):

```bash
idf.py build
idf.py flash
```

If the device is not found, hold the power button until the green light blinks, release it and try again. If you update a copy that you have already built, delete
`.pio` first (with ESP-IDF, `build`).

## Simulator

Most of Capitano also runs on a computer, without the device, and two simulators can play together: [simu/README.md](simu/README.md).

## Status

Work in progress. Every feature is compiled and seen in the simulator, which tests neither radio, infrared, sound, vibration nor battery. Only a part has been tried on
the StopWatch: see the table in [CLAUDE.md](CLAUDE.md#progress), where the older rows were tried on the Chain Captain, and [docs/stopwatch.md](docs/stopwatch.md).

## Documents

| Topic | Document |
|---|---|
| The StopWatch: differences, limits, tests | [stopwatch.md](docs/stopwatch.md) |
| Display, touch and speed | [oled.md](docs/oled.md), [touch-and-buttons.md](docs/touch-and-buttons.md), [speed.md](docs/speed.md) |
| Menu, startup and screensavers | [system.md](docs/system.md) |
| Alarms, timers and turns | [alarm.md](docs/alarm.md), [timers-and-turns.md](docs/timers-and-turns.md) |
| Assistant | [ai-assistant.md](docs/ai-assistant.md) |
| Infrared | [remotes.md](docs/remotes.md), [universal.md](docs/universal.md), [quick-keys-and-meteors.md](docs/quick-keys-and-meteors.md) |
| Lab | [phases-4-6.md](docs/phases-4-6.md), [phase-7.md](docs/phase-7.md), [lan-ports.md](docs/lan-ports.md) |
| Sound Maker | [sound-maker.md](docs/sound-maker.md) |
| Games | [motion-games.md](docs/motion-games.md), [two-player-games.md](docs/two-player-games.md) |
| Settings and battery | [settings.md](docs/settings.md), [battery.md](docs/battery.md) |
| Backup and updates | [restore.md](docs/restore.md), [update.md](docs/update.md) |

## License

[MIT](LICENSE), like the original firmware by M5Stack. The codes of Universal Remote come from the
[Unleashed firmware](https://github.com/DarkFlippers/unleashed-firmware) (GPL-3.0): they are not in this repository, the device downloads them when asked. Weather data
by [Open-Meteo](https://open-meteo.com/).
