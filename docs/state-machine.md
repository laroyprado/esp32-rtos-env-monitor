# Alarm state machine

Implemented in `core/alarm_sm.c`, tested in `tests/test_alarm_levels.c` and `tests/test_alarm_silence_fail.c`.

```mermaid
stateDiagram-v2
    [*] --> NORMAL
    NORMAL --> WARN: value >= warn
    WARN --> NORMAL: value < warn - hysteresis
    WARN --> ALARM: value >= alarm
    ALARM --> WARN: value < alarm - hysteresis
    ALARM --> SILENCED: button
    SILENCED --> ALARM: temperature +2 C since the button
    SILENCED --> WARN: back under the alarm level
    NORMAL --> SENSOR_FAIL: 3 invalid readings in a row
    WARN --> SENSOR_FAIL: 3 invalid readings in a row
    ALARM --> SENSOR_FAIL: 3 invalid readings in a row
    SILENCED --> SENSOR_FAIL: 3 invalid readings in a row
    SENSOR_FAIL --> NORMAL: 3 valid readings in a row
```

Temperature and humidity each have their own level; the state follows the worse one.
After a sensor failure the levels start again from NORMAL, so a room that is still hot goes
straight back to ALARM on the third valid reading.

| State | LED | Buzzer |
|---|---|---|
| NORMAL | off | off |
| WARN | 1 Hz | off |
| ALARM | 5 Hz | on |
| SILENCED | 5 Hz | off |
| SENSOR_FAIL | two short flashes a second | off |

A sensor failure can never be silenced: the button does nothing in that state.

Default limits (examples, the logic is the point):

| Quantity | Warn | Alarm | Hysteresis |
|---|---|---|---|
| Temperature | 30 C | 35 C | 1 C |
| Humidity | 75 % | 85 % | 3 % |
| Pressure | no alarm | no alarm | logged only |
