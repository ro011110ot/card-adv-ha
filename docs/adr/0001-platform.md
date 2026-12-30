# ADR 0001: ESP-IDF without PSRAM

- Status: accepted (2026-12-30), memory measured on the device
- Date: 2026-12-30

## Context

This project is a port of [tdeck-ha](https://github.com/ro011110ot/tdeck-ha). The
Cardputer Adv has an ESP32-S3FN8: 8 MB flash and **no PSRAM** (the board description in
M5GFX says `psram_mb: 0`). tdeck-ha used about 670 KB of PSRAM, 512 KB of it to receive
messages of Home Assistant. Here about 300 KB of RAM must be enough for everything.

## Decision

Keep ESP-IDF v6.1.1, C and LVGL, and change how memory is used:

- `ha_stream.c` parses messages while they arrive. A filter for each kind of request keeps
  only the members that are used, and complete objects can be dropped at once. The tree of
  one message may take 56 KB; the message itself may have any size.
- The values of graphs are averaged while they arrive, 60 points per line.
- Texts of Home Assistant are loaded only for the domains in the open view.
- A view stops adding tiles when less than 40 KB are free, and says so. Pages are not opened
  below 28 KB. JSON may not use the last 24 KB.
- Wi-Fi gets few buffers, TLS buffers exist only while data arrives, and more code runs from
  flash instead of RAM.

## Consequences

- A message that does not fit is skipped and reported, the connection stays.
- After a connection loss the old view stays visible until the new one has arrived. If both do
  not fit, the old one is removed and the dashboard is loaded once more.
- If LVGL gets no memory, the device restarts, because LVGL cannot go on.
- The log prints free memory, the largest message and the unused stack every minute.

## Measured on the device (2026-12-30, 8 minutes, `wss`, several dashboards with graphs)

| Situation | Free | Lowest | Largest block |
| --- | --- | --- | --- |
| Start, before Wi-Fi is connected | 206 KB | 196 KB | 164 KB |
| Connected, first view | 103 KB | 90 KB | 55 KB |
| Large views and graphs | 57 KB | 26 KB | 24 KB |

The largest message tree was 32 KB. Every stack kept at least 4.8 KB. The limits stay as they
are. Tested in the simulator only: a new connection while a large view is open.
