# Failure modes

What can go wrong, how the firmware notices and what it does. Each line points to the test that covers it.

| Failure | Detected by | Reaction | Test |
|---|---|---|---|
| Sensor does not answer (loose wire) | I2C error after 3 attempts | the reading counts as invalid; after 3 in a row the state is SENSOR_FAIL and the fault counter grows | `sim_loose_wire`, `host_fake_bme280_test` |
| Wrong chip | register 0xD0 is not 0x60 | the sensor is not used; `bad_chip_id` is logged once | `sim_wrong_chip` |
| Impossible reading | outside the physical range, or a jump larger than a room can produce | the sample is thrown away, `sample_rejected` is logged, the filter and the reference value stay as they were | `sim_absurd_reading`, `test_validate` |
| Queue full | send to a full queue | the oldest item is dropped and counted in `drops` | `host_faults_test`, `host_os_test` |
| Task stuck | the task does not set its liveness bit | `task_stalled` names it, the watchdog is not fed, the chip resets | `sim_display_stuck`, `host_supervisor_test` |
| I2C bus held | the mutex cannot be taken in 200 ms | `mutex_timeout` is logged; the task carries on without the bus for that cycle | `sim_bus_stuck` |
| Unexpected reset | `esp_reset_reason()` at boot | logged as the `boot` event (not covered by a host test) | none |

Known gaps: the watchdog on the host is a flag, not a real reset; a mutex held forever is only
detected from the outside (the sensor times out, the display task is reported as stalled).
