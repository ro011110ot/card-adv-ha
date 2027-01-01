Standalone firmware for the **M5Stack Cardputer Adv** to show and control Home Assistant.

## Changes

- The device tries to reach Home Assistant at least every 10 seconds. Before, it could wait up
  to a minute, for example after a restart of the router.

To update a standalone installation without losing the settings, see
[Without the Launcher](https://github.com/ro011110ot/card-adv-ha/blob/v@VERSION@/README.md#without-the-launcher).

## Which file do I need?

| Your device | Download | What happens |
| --- | --- | --- |
| **With** the [bmorcelli Launcher](https://github.com/bmorcelli/Launcher) | `card-adv-ha-@VERSION@-launcher.bin` | Installed as one more app. The Launcher and your other firmware stay. |
| **Without** the Launcher | `card-adv-ha-@VERSION@-standalone.bin` | Written to address `0x0`. **Replaces everything on the device**, also the Launcher, other firmware and stored settings. |

Do not swap them: the launcher file does not start when it is written to `0x0`, and the
standalone file is not meant for the Launcher.

### Launcher

Copy `card-adv-ha-@VERSION@-launcher.bin` to the SD card, or upload it in the web page of the
Launcher, and install it there. It needs a partition of 1664 KB.

### Standalone

Hold **G0** while you connect the USB cable, then run:

```bash
esptool --chip esp32s3 write-flash 0x0 card-adv-ha-@VERSION@-standalone.bin
```

Press reset afterwards.

## Then

Create a long-lived access token in Home Assistant and follow the setup on the device. See the
[README](https://github.com/ro011110ot/card-adv-ha/blob/v@VERSION@/README.md) and the
[configuration](https://github.com/ro011110ot/card-adv-ha/blob/v@VERSION@/docs/configuration.md).

## Please note

- Only for the Cardputer **Adv**, not for the first Cardputer.
- Wi-Fi password, access token and PIN are stored **unencrypted** on the device. If you lose
  it, delete the token in Home Assistant.
- What was tested on a real device is listed in the README under
  [Status](https://github.com/ro011110ot/card-adv-ha/blob/v@VERSION@/README.md#status).

`SHA256SUMS` contains the checksums of both files.
