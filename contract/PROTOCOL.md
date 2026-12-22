# CAN contract

The monitor sends one frame per second. `signals.cfg` in this folder is the
machine readable version; it uses the same format as the signal list of
[cpp-can-gateway](https://github.com/laroyprado/cpp-can-gateway), so the gateway can decode
the monitor without any change to its code.

| Field | Bits (Intel order) | Type | Scale | Unit |
|---|---|---|---|---|
| temp_c | 0..15 | signed | 0.01 | degC |
| hum_pct | 16..31 | unsigned | 0.01 | % |
| press_hpa | 32..47 | unsigned | 0.1 | hPa |
| alarm_state | 48..55 | unsigned | 1 | enum |
| fault_count | 56..63 | unsigned | 1 | count, saturates at 255 |

CAN id `0x200`, standard 11-bit, 8 data bytes, 500 kbit/s.

`alarm_state`: 0 normal, 1 warn, 2 alarm, 3 silenced, 4 sensor_fail.

Pressure is sent with a resolution of 0.1 hPa, so it can differ from the JSON value by up to 5 Pa.

Frames can also be written in `candump -L` format, which `cangw --replay` reads:

```
(1700000001.000000) can0 200#9F09001496270000
```
