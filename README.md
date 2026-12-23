# esp32-rtos-env-monitor

Work in progress: an environmental monitor for the ESP32 built on FreeRTOS.
It reads a BME280 (temperature, humidity, pressure), classifies the readings
with a hysteresis alarm, and reports them as JSON lines and as CAN frames.

The decoding logic is plain C that runs on a PC, so it is tested without a board.

## Build and test on a PC

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest` runs the unit tests of the core and the scenario simulations (see `scenarios/`).
