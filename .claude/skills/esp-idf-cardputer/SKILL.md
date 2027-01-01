---
name: esp-idf-cardputer
description: ESP-IDF v6.1.1 work for the M5Stack Cardputer Adv. Use when building, flashing or monitoring the firmware, changing sdkconfig, partitions, NVS, tasks or memory use, writing drivers (display, keyboard, SD, battery), or preparing images for the bmorcelli Launcher.
---

# ESP-IDF on the Cardputer Adv

Built 2026-12-30 with ESP-IDF v6.1.1, GCC esp-15.2.0_20251204 and esptool 5.7.0.
Tested on a Cardputer Adv on 2026-12-30 through the Launcher: display, keys, Wi-Fi, TLS,
dashboards, switching, graphs and the battery display (2027-01-01). The standalone image was
installed and started too. After a restart of the router names were not resolved for about a
minute, then the device connected again.
Update this after each hardware test, and compare the ELF hash in the boot log with the
build.

`esp_websocket_client` 1.9.0 leaves the TLS fields of `WEBSOCKET_EVENT_ERROR` uninitialised.
Read them in `DISCONNECTED` or `CLOSED`, and only for `WEBSOCKET_ERROR_TYPE_TCP_TRANSPORT`.
Before this was fixed, certificate messages could be wrong.

## Hard rules

- Never burn eFuses and never enable flash encryption or secure boot without the user's
  explicit approval. It is irreversible and can break the Launcher and other firmware.
- Never call `nvs_flash_erase()`, `idf.py erase-flash` or `esptool erase-flash`. NVS is
  shared with the Launcher and other firmware. If `nvs_flash_init()` fails, show an error.
- Before the first flash, explain how the Launcher and other firmware survive, then wait.
- Say "built", "simulator tested" or "device tested". Never imply more than was done.

## Commands

`tools/idf.sh` sets up the environment; run it from `firmware/`:

```bash
../tools/idf.sh idf.py set-target esp32s3
../tools/idf.sh idf.py build
../tools/idf.sh idf.py size
../tools/idf.sh idf.py merge-bin -o merged.bin
../tools/idf.sh idf.py -p /dev/ttyACM0 monitor
```

`idf.py flash` writes bootloader, partition table and app: it replaces the Launcher.
Do not use it on a device that runs the Launcher. See
[references/launcher.md](references/launcher.md).

`firmware/components/board` holds all hardware access. Its `board.h` has no ESP-IDF
types, so UI code also builds on the PC. `components/net` holds Wi-Fi, WebSocket, setup
page and mDNS; `main/` connects everything (tasks, NVS, SD file, inputs).

## Release

`tools/release.sh` builds committed source in `firmware/build/release` with
`sdkconfig.defaults` only and writes the images and checksums to `dist/`. The first run
takes over ten minutes, later ones use ccache. The build is reproducible, so there is no
compile time in the image. The version is in `firmware/CMakeLists.txt`.
A pushed tag `v<version>` runs the same script in `.github/workflows/release.yml`, then all
tests, and publishes the Launcher image. Start the workflow by hand to test without release.

## References

- [references/hardware.md](references/hardware.md): pins, display, SD card,
  battery, keyboard controller and layout
- [references/launcher.md](references/launcher.md): images, partitions, NVS, install paths
- [references/idf-notes.md](references/idf-notes.md): v6 API changes, memory, tasks, errors
