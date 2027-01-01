<div align="center">

# CardAdv-HA

**Your Home Assistant dashboards on the M5Stack Cardputer Adv, controlled by keyboard.**

[![Release](https://img.shields.io/github/v/release/ro011110ot/card-adv-ha)](https://github.com/ro011110ot/card-adv-ha/releases/latest)
[![Build](https://github.com/ro011110ot/card-adv-ha/actions/workflows/release.yml/badge.svg)](https://github.com/ro011110ot/card-adv-ha/actions/workflows/release.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

| | | |
| :---: | :---: | :---: |
| ![Tiles of a room](docs/images/rooms.png) | ![Gauges of a server](docs/images/system.png) | ![Graph of the last 24 hours](docs/images/graph.png) |
| Dashboards | Gauges and sensors | Graphs |
| ![Page of a light](docs/images/light.png) | ![Menu with views and dashboards](docs/images/menu.png) | ![Maintenance area](docs/images/maintenance.png) |
| Controls | Menu | Maintenance |

<sub>Screenshots of the PC simulator with sample data</sub>

</div>

## Features

- **Your dashboards, nothing to configure twice:** views, cards and names come from Home
  Assistant, with live values and graphs.
- **Controls:** lights, switches, climate, covers, media players, fans, times and more.
- **Made for the keyboard:** every function has a key, see [Keys](#keys).
- **Easy setup:** by phone or PC, on the device, or with a file on the SD card.
- **Languages:** English and German built in, others from the SD card.
- **Your layout:** columns, colours, menu and hidden cards can be changed with a file.
- **Maintenance area** (optional, with PIN): updates, repairs, errors, backup and restart.
- **No integration or add-on** needed in Home Assistant, `https` with certificate check.

## Which file do I need?

Download from the [latest release](https://github.com/ro011110ot/card-adv-ha/releases/latest):

| Your device | File | Your other firmware |
| --- | --- | --- |
| With the [bmorcelli Launcher](https://github.com/bmorcelli/Launcher) (recommended) | `card-adv-ha-VERSION-launcher.bin` | stays |
| Without the Launcher | `card-adv-ha-VERSION-standalone.bin` | **is deleted** |

### With the Launcher

Copy the file to the SD card or upload it in the web page of the Launcher, and install it
there. It needs a partition of 1664 KB. If an update does not fit into the old partition,
delete only `cardad` in the Launcher and install again. The settings stay.

### Without the Launcher

> [!WARNING]
> This replaces **everything** on the device: the Launcher, its partition table, other
> firmware and all stored settings.

Hold G0 while you connect the USB cable, then run this and press reset afterwards:

```bash
esptool --chip esp32s3 write-flash 0x0 card-adv-ha-VERSION-standalone.bin
```

**Update and keep the settings:** if the standalone image is already installed, write only the
app, which is the launcher file, to its place:

```bash
esptool --chip esp32s3 write-flash 0x10000 card-adv-ha-VERSION-launcher.bin
```

Never do this on a device with the Launcher, it would overwrite the Launcher.

## Status

| Tested on a Cardputer Adv | Tested in the simulator only |
| --- | --- |
| Installation with and without the Launcher, display, keys, text input, brightness, battery display, Wi-Fi, `https`, dashboards, switching, graphs, Esc to the first entry, new connection after a restart of the router, 25 minutes without interruption | Setup with a phone, maintenance actions, a new connection while a large view is open |

Reports are welcome in the [issues](https://github.com/ro011110ot/card-adv-ha/issues).

## Access token

In Home Assistant open your profile > Security > Long-lived access tokens and create one for
the device alone. A normal user is enough for the dashboards, see
[Maintenance](#maintenance) for the rights.

## Setup

On the first start the device offers three ways, all with the same values:

1. **Phone or PC:** the device opens its own Wi-Fi with a random password and shows a QR
   code. Open `http://192.168.4.1` and fill in the form.
2. **On the device:** choose the Wi-Fi and Home Assistant, type password and token.
3. **SD card:** copy [`docs/config.example.json`](docs/config.example.json) to
   `/card-adv-ha/config.json` and fill it in.

All fields, precedence and security notes: [`docs/configuration.md`](docs/configuration.md).
Change or delete the settings later in the menu under Settings.

Dashboards, views and cards are read from Home Assistant, nothing is built into the code.
The language follows Home Assistant ([languages](docs/languages.md)). Columns, colours,
menu and hidden cards can be changed with a file ([layout](docs/layout.md)).

## Keys

No key needs Fn, except while a text is typed.

| Key | Action |
| --- | --- |
| `;` / `.` (up / down) | Previous / next entry, scrolls long texts. Repeats while held |
| `,` / `/` (left / right) | Entry to the left / right. On a value: decrease / increase |
| Enter | Activate the entry: switch, open, confirm. On a value: type it |
| Hold Enter (0.6 s), `h` | Hold action of the card, or details |
| Esc (`` ` ``) | To the first entry, from there one page back. On a view the first entry is the menu |
| Backspace | One page back |
| Button G0, `m`, Tab | Open the menu (on a view) |
| `n` / `p` | Next / previous view |

While a text or PIN is typed:

| Key | Action |
| --- | --- |
| Letters, digits, symbols | Type. A PIN takes digits only |
| Shift (Aa) | Hold it for capital letters and the upper symbols |
| Backspace | Delete a character. In an empty field: one page back |
| Enter | Accept |
| Fn + arrow | Move to another entry or scroll |
| Fn + Esc | Cancel, one page back |

If the display is off, the first key only turns it on. Ctrl, Opt and Alt have no function.

## Maintenance

Off by default. Turn it on under Menu > Settings and choose a PIN with 4 to 8 digits. After
three wrong attempts the next one has to wait 30 seconds, then twice as long each time, up
to one hour. The area locks itself after two minutes without input. A forgotten PIN can only
be removed with "Reset all settings".

It shows version, updates, repairs and the last errors, and can check the configuration,
reload YAML, create a backup, install updates, and restart apps, Home Assistant or the host.
Only actions that your installation offers are shown. Everything that changes something asks
first. The device **cannot turn a host on again** after shutting it down.

| Token of | Dashboards | Overview | Errors and actions |
| --- | --- | --- | --- |
| a normal user (recommended) | yes | yes | no |
| an administrator | yes | yes | yes |

For maintenance create a separate administrator for the Cardputer, so that you can revoke its
token alone. The PIN protects the menu, not the token: it is stored unencrypted, see
[docs/adr/0003-secrets.md](docs/adr/0003-secrets.md).

## Known limits

- The token is stored unencrypted, see [ADR 0003](docs/adr/0003-secrets.md).
- Certificates are checked against known authorities or your own CA, but not for expiry.
- Graphs need long-term statistics, so only sensors with a `state_class` have lines.
  At most 4 graphs per view and 4 lines per graph.
- English and German are built in, see [languages](docs/languages.md) for others.
- Unsupported cards, such as maps and cameras, appear as a simple tile with type and entity.
- The device has no PSRAM. A view shows up to 100 items, fewer if the memory runs out, and
  a very large dashboard may be refused. See [ADR 0001](docs/adr/0001-platform.md).

## Build

Needs ESP-IDF v6.1.1, see `tools/idf.sh` for the expected paths.

```bash
tools/idf.sh idf.py -C firmware build   # for development
tools/release.sh                        # both release images in dist/, from committed source
```

A pushed tag such as `v0.1.0` lets GitHub build, test and publish a release
(`.github/workflows/release.yml`). It must match the version in `firmware/CMakeLists.txt`.

Do not use `idf.py flash` on a device with the Launcher: it replaces the Launcher too.

## Layout

| Path | Content |
| --- | --- |
| `firmware/` | ESP-IDF project |
| `firmware/components/` | `board` hardware, `config` settings, `ha` client, `net` network, `ui` screens |
| `sim/` | PC simulator and unit tests |
| `tools/mock_ha/` | Mock server and end-to-end tests |
| `tools/fonts/` | Generator for fonts and icons |
| `tools/ha_probe/` | Read-only survey of the dashboards of an instance |
| `docs/adr/` | Decisions |

## Tests

```bash
cmake -S sim -B sim/build -G Ninja      # after the first firmware build
ninja -C sim/build && sim/build/test_ha
sim/build/test_config docs/config.example.json
sim/build/test_keymap
cd tools/mock_ha && uv run pytest -n 3
uv run python screenshots.py              # renews docs/images
```

## License

MIT, see [LICENSE](LICENSE).

## Third-party material

Montserrat (SIL Open Font License 1.1) and Material Design Icons (Apache License 2.0) are
included as generated bitmap fonts. The images contain ESP-IDF, mDNS, the WebSocket client
and `esp_lvgl_port` (Apache License 2.0), LVGL and cJSON (MIT), and other libraries that come
with ESP-IDF.

CardAdv-HA is a port of [tdeck-ha](https://github.com/ro011110ot/tdeck-ha) for a device with a
smaller screen, no touch and no PSRAM. It is not affiliated with Home Assistant or M5Stack.
