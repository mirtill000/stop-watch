# Capitano for StopWatch

The [M5Stack StopWatch](https://docs.m5stack.com/en/core/StopWatch) (C152) with the apps of Capitano: clock and alarms, weather, notes,
Wi-Fi and Bluetooth tools, games moved by tilting, and more. It comes from Capitano for the Chain Captain (C160), which comes from the
[User Demo of M5Stack](https://github.com/m5stack/M5Chain-Captain-UserDemo).

**Status: compiled and seen in the simulator, not yet tried on a device.** Differences, limits and the tests to do are in
[docs/stopwatch.md](docs/stopwatch.md).

![Menu](docs/ui/stopwatch/menu.png)

## Build

[ESP-IDF v5.5.5](https://docs.espressif.com/projects/esp-idf/en/v5.5.5/esp32s3/index.html):

```bash
python3 ./fetch_repos.py
idf.py build
```

Or PlatformIO: `python3 ./fetch_repos.py && pio run`.

## Flash

Make a [backup](docs/restore.md) first: the data of the original firmware are lost.

```bash
pio run -t upload        # or: idf.py flash
```

## Simulator

See [simu/README.md](simu/README.md).
