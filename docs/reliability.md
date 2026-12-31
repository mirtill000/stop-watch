# Reliability, version 0.33.0

Clock, saved settings and measurements, after an analysis asked by the user. Status: compiled, tested with logic tests and in the
simulator. Nothing has been tried on the device yet.

## Clock

- **Time from the network** (`main/hal/hal_time_sync.cpp`, rules in `time_sync.h`). The switch "Automatic Wi-Fi Time Sync" was in
  the original firmware too, but no code used it. Now the time is asked to `pool.ntp.org` when Wi-Fi is already on for something
  else, at most every 6 hours. Sync Now turns Wi-Fi on, since 0.37.0 (`docs/settings.md`).
- **At the start, since 0.41.1:** with Automatic Sync, a time zone and a saved network, the menu turns Wi-Fi on for a few seconds
  after each start, and then once a day while the device is used (`app_launcher/clock_check.cpp`). An app that opens stops it.
- **Hours behind after the device was off**, reported by the user on the StopWatch. When the clock chip has lost its supply the firmware
  starts it from the time of the compilation. The chip goes over to its second supply only with the bit INIEN of register 0x1F, that
  was never set: `rtcInit()` sets it since 0.41.1, as M5Unified does. Likely cause, to be confirmed on the device; with an empty
  battery the time is lost anyway, and only the network brings it back.
- **Only after a time zone is chosen.** The clock chip keeps UTC. Who left the zone at UTC and set the local time by hand would
  see the clock move by hours: with UTC the network is not asked, and the switch says "Choose the time zone".
- **Daylight saving time:** Settings, Date & Time, Time Zone has 38 cities before the fixed offsets
  (`main/apps/app_settings/time_zones.h`, rules of the tz database). A fixed offset already chosen stays as it is.
- **Alarms** when the clock moves (`alarm_service.cpp`, `real_time.h`):

  | What happens | Alarm |
  |---|---|
  | 02:30 does not exist, in spring | rings at 03:00 |
  | 02:30 comes twice, in autumn | rings the first time only |
  | The network corrects a few seconds or minutes | rings once |
  | The clock is set by hand, or corrected by 2 minutes or more | back: it rings again; forwards: only what was within 10 minutes |
  | The device is off during the change | the power chip is asked for the real seconds left, so it wakes on time |

## Settings memory

24 KB, also used by Wi-Fi, Bluetooth and the radio. In intense use it could reach about 90%, by estimate, and then nothing more is
saved. The three longest texts moved to the storage (`common/moved_text`, folder `data`): forecast, devices of LAN Devices, trusted
access points of Wi-Fi Guard. They move by themselves the first time they are read. The partitions do not change.

After "Go back" to 0.32.0 these three look empty there: the city stays, LAN Devices shows all as new, Wi-Fi Guard learns again.

## Check-up

Settings, Device check, Check-up (since 0.37.0). Everything is measured when the page opens and nothing leaves the device.

| Section | Content |
|---|---|
| Last start | why it started, and since when |
| Last crash | reason, open app, version and time; kept after turning off. It does not tell the line of code |
| Frames per second | average and slowest picture of the last 5 games played since the start, at least 3 seconds each; under it the time of a picture that goes to enlarge it and send it to the panel |
| Memory | internal: free, lowest since the start, largest block; then PSRAM |
| Storage | settings and files, in percent |
| Battery, Last standby, Clock | level and voltage, last long standby, last time from the network |

Wi-Fi Channels now draws 30 pictures per second instead of as many as possible.

## Tests

- `tests/clock_test.cpp`: zones, real seconds between two local times across the changes, when the network is asked.
- `tests/alarm_service_test.cpp`, `testClockSteps()`: the table of the alarms, except for the device that is off.
- Simulator: `CHAIN_CAPTAIN_SIMU_NTP` (time of the network, seconds since 1970) and `CHAIN_CAPTAIN_SIMU_CRASH` (text).

## Tests on the device

| What to do | Expected result |
|---|---|
| Choose the city, set the clock 5 minutes wrong, open Weather | the clock is right within a few seconds; Check-up says "Synced 0 min ago" |
| Time right, turn off with two presses, wait an hour with no Wi-Fi around, turn on | the time is still right |
| Turn on with a saved network around, wait 20 seconds | Check-up, Clock says when it was synced |
| An alarm 3 minutes later, with the device off | it turns on and rings at the right time |
| Weather, LAN Devices and Wi-Fi Guard after the update | city, forecast and known devices are still there |
| Play three games, then Check-up | 30 or more for each: write the values in `docs/motion-games.md` |
| Check-up after a day of use | write lowest memory and settings in `docs/size.md` |
| Wi-Fi Channels | the bars still move smoothly |
