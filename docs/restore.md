# Backup and restore

Status: **neither backup nor restore was tried on a StopWatch**. The backup was done on a Chain Captain (reported by the user).

The backup contains the saved Wi-Fi passwords: keep it private and outside the repository.

## Backup (read only)

Connect the StopWatch to the computer via USB-C, then from the root of the repository:

```bash
python3 -m pip install esptool==4.14.0
python3 tools/backup_flash.py --port PORT
```

`PORT` is for example `/dev/ttyACM0` (Linux), `/dev/cu.usbmodem1101` (macOS) or `COM5` (Windows). The file goes to
`capitano-backup` in the home folder; `--output` chooses another one.

The script stops if `esptool` fails, then checks that the file is 16777216 bytes long and that it contains the bootloader and
the partition table, and saves the SHA-256 next to the file. It must end with `Backup OK`. With the original firmware a `NOTE` says that
the first flash of Capitano loses the data on the device: they are in the backup.

| Date | Bytes | SHA-256 |
|---|---|---|
| to do | | |

Keep a second copy on another disk.

## Full restore

It rewrites all 16 MB: it brings firmware, settings, IR signals and recordings back to the moment of the backup and erases
everything saved afterwards.

```bash
python3 tools/backup_flash.py --check BACKUP.bin
python3 -m esptool --chip esp32s3 --port PORT write_flash --flash_size keep 0x0 BACKUP.bin
```

The SHA-256 shown by the first command must be equal to that in the table. `--flash_size keep` leaves the header of the
bootloader unchanged, so the result is identical to the backup.

Never use `espefuse`, nor encryption options: changes to the eFuses are irreversible.
