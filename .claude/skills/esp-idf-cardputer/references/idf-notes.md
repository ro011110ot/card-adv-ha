# ESP-IDF v6.1.1 notes

Source: local documentation in `$IDF_PATH/docs/en` and the spikes in this repository.

## Changes that break older examples

- The `json` component is gone: add `espressif/cjson` to `idf_component.yml`.
- `driver/i2c.h` is end of life, removal planned for v7.0: use `driver/i2c_master.h`.
- Depend on `esp_driver_gpio`, `esp_driver_spi`, `esp_driver_i2c` and so on, not `driver`.
- `idf_build_set_property(MINIMAL_BUILD ON)` before `project()` skips unused components.

## Memory

- No PSRAM: `malloc()` serves everything. Reasons and limits: `docs/adr/0001-platform.md`.
- `lv_malloc_core()` in `board/display.c` restarts the device when memory is missing. The
  hook for cJSON in `main.c` fails earlier, so that a large message cannot cause that.
- Draw buffers: `MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL`, 240 x 16 pixels, two of them.
- A `config_t` has about 4 KB: never put it on the stack of a task.

## Tasks

| Task | Core | Work |
| --- | --- | --- |
| LVGL port | 1 | Screens, keyboard |
| `network` | 0 | Wi-Fi, scan, mDNS, setup page, opens, closes and writes the WebSocket |
| `websocket_task` | 0 | Reads messages, calls the client |
| main | 0 | SD card, NVS, battery, clock, memory log |

- `board_ui_lock()` protects the UI and the client. Never hold it while calling
  `link_stop()` or `portal_stop()`: they wait for tasks that may need the lock.
- UI callbacks only set requests and wake the task that does the work.
- `esp_websocket_client_stop()` must not run in the task of the WebSocket client, so the
  client's `close()` only sets a flag.

## Known errors

| Symptom | Cause |
| --- | --- |
| `Tool doesn't match supported version` | Another Xtensa GCC on `PATH`, often from `export-esp.sh` |
| Clang used in the cross build | `CC=clang` from the shell; `tools/idf.sh` unsets it |
| No activation script for v6.1.1 | Installer did not create it; use `tools/idf.sh` |
| Boot loop after a flash mode change | Reported in earlier Cardputer work with octal flash mode; keep the default DIO/QIO |

## Console

`idf.py monitor` restarts the device. Use `monitor --no-reset` to watch a running one, and
never open the port twice: both readers lose lines.

`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` uses the built-in USB port. If a firmware breaks
USB, hold the button G0 during reset to enter download mode.
