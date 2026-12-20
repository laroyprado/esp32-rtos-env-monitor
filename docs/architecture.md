# Architecture

## Layers

```
 app/        FreeRTOS tasks (written against os.h, so they also run on a PC)
 core/       pure C: compensation, filter, validation, alarm state machine, JSON, CAN frame
 drivers/    BME280 driver, written against hal.h (I2C register access)
 ports/
   esp32/    FreeRTOS, I2C, GPIO, TWAI (CAN), UART
   host/     threads, a fake BME280 on a fake I2C bus, scenario files
```

`core/` never includes anything from the ESP32. That is the part with the
unit tests. `app/` and `drivers/` only talk to `os.h` and `hal.h`, so the same
task code runs on the board and in the host simulation.

## Tasks

| Task | Prio | Period | Input | Output |
|---|---|---|---|---|
| supervisor_task | 6 | 500 ms | liveness bits (event group) | feeds the watchdog |
| sensor_task | 5 | 1 s | I2C bus (mutex) | `q_raw` |
| process_task | 4 | on event | `q_raw` | `q_class` |
| alarm_task | 3 | on event, 100 ms tick | `q_class`, button notification | LED, buzzer, `q_latest`, `q_log`, CAN frame |
| display_task | 2 | 500 ms | `q_latest` (length 1, overwrite) | OLED (I2C, mutex) |
| logger_task | 1 | on event | `q_log` | JSON line on the UART |

The alarm state machine lives in `alarm_task` because the button silences it:
keeping both in one task avoids a second queue just to carry the button back.

## Data flow

1. read 8 bytes from the BME280 (registers 0xF7..0xFE)
2. compensate with the integer formulas from the datasheet
3. validate (physical range, impossible jump)
4. moving average over 5 samples
5. classify with hysteresis
6. outputs: OLED, LED, buzzer, JSON, CAN

Steps 2 to 5 are in `core/`.

## Synchronisation

- queues: `q_raw`, `q_class`, `q_log` have a fixed length; when full the oldest item is dropped and counted.
- `q_latest` has one slot and is overwritten, so the display always shows the newest value.
- one mutex guards the I2C bus (sensor and display share it), with priority inheritance on the board.
- the button interrupt only notifies `alarm_task`.
- every task sets a bit in an event group once per cycle; the supervisor feeds the watchdog only when all bits arrived inside the deadline.
