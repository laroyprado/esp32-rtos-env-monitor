# esp32-rtos-env-monitor

![ci](https://github.com/laroyprado/esp32-rtos-env-monitor/actions/workflows/ci.yml/badge.svg)

This is a small environmental monitor for the ESP32, built around FreeRTOS. A BME280 sensor is read
by one task and cleaned up by another. An alarm state machine with hysteresis classifies the values,
and the result goes out as JSON lines on the UART and as CAN frames. A supervisor task feeds the
watchdog only while every other task has reported in.

I kept the logic that decides things (sensor compensation, filter, validation, alarm states, JSON and
CAN encoding) in plain C with no RTOS and no hardware, so its unit tests run on a PC. The tasks use two
thin interfaces, `os.h` and `hal.h`. That lets the same task code run on the PC too, against a fake
BME280 driven by scenario files. I wrote it that way because I had no board while building it.

## Status

| Part | State |
|---|---|
| `core/` (compensation, filter, validation, alarm, JSON, CAN frame) | done, unit tested |
| Tasks, queues, mutex, notification, supervisor on the host port | done, tested with scenarios (see below) |
| CAN output decoded by [cpp-can-gateway](https://github.com/laroyprado/cpp-can-gateway) | checked on the simulated log |
| ESP32 port (`ports/esp32`) | builds with ESP-IDF 5.4 (`idf.py build`), **not run on a board yet** |
| OLED (SSD1306) driver | written, tested on the host against a fake display; **not tried on a real panel** |
| Real hardware run | not done: no photo, no real log yet |

## Build and test on a PC

Needs a C11/C++20 compiler and CMake 3.20+.

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run a scenario and look at what the firmware prints:

```
build/sim_host --scenario scenarios/heat_up.csv --out run.jsonl --candump run.candump
```

The room heats up, the alarm sounds, the button silences it, it cools down (excerpt, one line per second):

```
{"t":0,"event":"sensor_ready"}
{"t":38,"event":"state_change","detail":"warn"}
{"t":38,"temp_c":30.34,"hum_pct":50.0,"press_hpa":1013.0,"state":"warn","faults":0}
{"t":49,"event":"state_change","detail":"alarm"}
{"t":49,"temp_c":35.23,"hum_pct":50.0,"press_hpa":1013.0,"state":"alarm","faults":0}
{"t":60,"event":"state_change","detail":"silenced"}
{"t":60,"temp_c":36.50,"hum_pct":50.0,"press_hpa":1013.0,"state":"silenced","faults":0}
```

## How it is organised

```mermaid
flowchart LR
    S[BME280] -- I2C --> T1[sensor_task<br/>prio 5, 1 s]
    T1 -- q_raw --> T2[process_task<br/>prio 4]
    T2 -- q_class --> T3[alarm_task<br/>prio 3]
    B((button ISR)) -. notification .-> T3
    T3 -- q_latest --> T4[display_task<br/>prio 2]
    T3 -- q_log --> T5[logger_task<br/>prio 1]
    T3 --> O[LED + buzzer]
    T3 -- CAN 0x200 --> C[CAN bus]
    T5 --> U[UART JSON]
    SV[supervisor_task<br/>prio 6] -. liveness bits .- T1 & T2 & T3 & T4 & T5
    SV --> W[watchdog]
```

| Piece | How it works |
|---|---|
| queues (`q_raw`, `q_class`, `q_log`) | fixed size; when full the oldest item is dropped and counted |
| `q_latest` | one slot, overwritten, so the display always gets the newest value |
| I2C mutex | sensor and display share the bus; priority inheritance on the board; timeouts are handled |
| button interrupt | only debounces and notifies `alarm_task` |
| event group + supervisor | each task sets a bit per cycle; the watchdog is fed only when all five arrived in time |

More detail: [architecture](docs/architecture.md), [state machine](docs/state-machine.md),
[failure modes](docs/failure-modes.md), [wiring](docs/wiring.md), [datasheets](docs/datasheets/README.md).

```
core/        pure C: BME280 compensation, filter, validation, alarm states, JSON, CAN frame
drivers/     BME280 driver on top of hal.h, SSD1306 OLED driver
app/         the FreeRTOS tasks, written against os.h
include/     os.h and hal.h: the two interfaces to the outside
ports/host/  threads, a fake BME280 on a fake I2C bus, scenario player, sim_host
ports/esp32/ FreeRTOS, ESP-IDF drivers, main
scenarios/   CSV files that drive the fake sensor
contract/    CAN layout shared with cpp-can-gateway
tests/       unit tests (test_*.c), host tests (host_*.c), scenario checks
```

## Connected to cpp-can-gateway

The monitor sends one CAN frame per second (id `0x200`). `contract/signals.cfg` describes it in the
signal list format of [cpp-can-gateway](https://github.com/laroyprado/cpp-can-gateway), which then
decodes it without changes and can store it in SQLite or publish it over MQTT.
`tools/replay_in_gateway.py` runs a scenario, replays the CAN log in the gateway and compares
the decoded temperatures with the ones the monitor printed. See [integration](docs/integration.md).

## What the tests cover

- BME280 compensation against a float reference and against a worked example (temperature and pressure; humidity is only checked against the float version)
- moving average, range and jump validation, hysteresis, silence, sensor failure and recovery
- JSON and CAN encoding, and that `contract/signals.cfg` matches what the code packs
- the OS layer (queues, drop-oldest, mutex timeout, notification), the fake sensor, and the driver
- scenarios: heat up and silence, loose wire, impossible readings, humidity alarm, wrong chip, stuck task (watchdog), busy bus, full log queue

## Limits and open work

- The host simulation does not model priorities: the host scheduler decides. Priority inheritance is only real on the board.
- Simulated time can run faster than real time (`--speed`), but short delays are only approximate, so scenario checks look for events, not exact timestamps.
- The thresholds are examples. The point is the logic, not the numbers.
- Sensor accuracy figures come from the BME280 datasheet (revision 1.23); nothing here was measured on hardware.
- Task stacks are 4096 bytes by estimate. Nobody has measured them yet.

What is still open is in the issues: running on a real board ([#1](../../issues/1)), the OLED on a real
panel ([#2](../../issues/2)), an ESP32 build in CI ([#4](../../issues/4)) and stack measurements
([#5](../../issues/5)).

## License

MIT, see [LICENSE](LICENSE).

## Contributing

If you read through the code and something looks wrong, tell me: open an issue or comment on a pull
request. More in [CONTRIBUTING.md](CONTRIBUTING.md).
