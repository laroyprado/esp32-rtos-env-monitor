# ESP32 port

The board build of the firmware: the same `core/`, `drivers/` and `app/` sources as the
host simulation, with these three files underneath them:

| File | What it does |
|---|---|
| `main/os_freertos.c` | `os.h` on FreeRTOS (queues, mutex with priority inheritance, event group, notifications) |
| `main/hal_esp32.c` | `hal.h` on ESP-IDF: I2C master, GPIO, TWAI (CAN), task watchdog |
| `main/main.c` | boot, reset reason, button interrupt, starts the tasks |

```
cd ports/esp32
idf.py set-target esp32
idf.py build
```

**Status:** builds with ESP-IDF 5.4 for the classic ESP32 (`idf.py build`, about 230 KB of the 1 MB
app partition). Not run on a board yet. The OLED driver is not written (`hal_display_draw` only logs);
everything else the host tests exercise goes through the same task code.
