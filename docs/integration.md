# How this repository connects to the others

```
 BME280 ──I2C──► esp32-rtos-env-monitor ──CAN 0x200──► cpp-can-gateway ──► JSON / SQLite / MQTT
                       │
                       └─ UART: JSON lines (debug and logs)
```

The monitor acts as a CAN node. The gateway already reads CAN frames, decodes signals from a
signal list and writes them out as JSON, SQLite or MQTT, so the monitor does not need a network
stack of its own.

## The contract

Two files describe the interface, and the repository that sends owns them:

- `contract/PROTOCOL.md`: frame id, layout, units, alarm state codes
- `contract/signals.cfg`: the same layout in the signal list format of the gateway

`tests/test_can_frame.c` decodes a packed frame with the rules written in `signals.cfg`
(bit start, length, sign, factor), so the file cannot drift away from the packing code without a test failing.

## Trying it without a board

The simulated monitor can write its CAN traffic in `candump -L` format, which the gateway replays:

```
build/sim_host --scenario scenarios/heat_up.csv --out run.jsonl --candump run.log
cangw --replay run.log --signals contract/signals.cfg
```

`tools/replay_in_gateway.py` does both steps and compares the temperatures the gateway decoded
with the ones the monitor printed itself.

## With a board

An ESP32 with a CAN transceiver (3.3 V type) on GPIO25/26 and a USB-CAN adapter on a Linux PC:

```
sudo ip link set can0 up type can bitrate 500000
cangw --can can0 --signals contract/signals.cfg --sqlite env.db
```

Not tried yet: this needs the hardware.

## Alternatives that were not chosen

- **ESP32 publishes MQTT directly.** Simpler to wire, but it needs Wi-Fi and a broker in the first
  version, and it skips the gateway, which is the other half of the story.
- **A third repository only for the protocol.** Worth it with three or more participants. With two,
  the sender owning the contract is less to maintain.
