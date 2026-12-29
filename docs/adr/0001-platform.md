# ADR 0001: ESP-IDF without PSRAM

- Status: accepted (2026-12-30), memory not measured on the device yet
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
- If LVGL gets no memory, the device restarts, because LVGL cannot go on.
- The limits above are estimates. The log prints free memory, the largest message and the
  unused stack every minute; adjust them after the first device tests.
