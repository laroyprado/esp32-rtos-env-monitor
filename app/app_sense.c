/* The two tasks that turn the sensor into clean readings. */
#include "app.h"
#include "bme280_regs.h"
#include "filter.h"
#include "validate.h"

/* Sleep until the next period boundary, without drifting. */
static void sleep_until(uint32_t *next, uint32_t period_ms) {
    *next += period_ms;
    uint32_t now = os_now_ms();
    int32_t wait = (int32_t)(*next - now);
    if (wait > 0) os_delay_ms((uint32_t)wait);
    else *next = now;                      /* we are late: do not try to catch up */
}

void app_sensor_task(void *arg) {
    app_t *a = (app_t *)arg;
    uint32_t next = os_now_ms();

    for (;;) {
        hal_fault_point("sensor_task");
        raw_msg_t m;
        m.t_ms = os_now_ms();
        m.i2c_ok = 0;

        if (!os_mutex_lock(a->i2c, I2C_LOCK_TIMEOUT_MS)) {
            os_atomic_inc(&a->faults);
            app_log_event(a, "mutex_timeout", "sensor_task");
        } else {
            if (!a->dev_ready) {
                int r = bme280_dev_init(&a->dev, BME280_ADDR_SDO_GND);
                if (r == BME_OK) {
                    a->dev_ready = 1;
                    a->last_init_err = 0;
                    app_log_event(a, "sensor_ready", NULL);
                } else if (r != a->last_init_err) {           /* say it once, not every second */
                    a->last_init_err = r;
                    app_log_event(a, r == BME_ERR_ID ? "bad_chip_id" : "sensor_not_found", NULL);
                }
            }
            if (a->dev_ready)
                m.i2c_ok = bme280_dev_read_burst(&a->dev, m.burst, 3) == BME_OK;
            os_mutex_unlock(a->i2c);
        }

        if (os_queue_send_drop_oldest(a->q_raw, &m)) os_atomic_inc(&a->drops);
        os_events_set(a->alive, ALIVE_SENSOR);
        sleep_until(&next, SENSOR_PERIOD_MS);
    }
}

void app_process_task(void *arg) {
    app_t *a = (app_t *)arg;
    avg_filter_t filter;
    validator_t validator;
    valid_limits_t limits = valid_default_limits();
    env_sample_t last_good = {0, 0, 0};

    filter_init(&filter, FILTER_WINDOW);
    validator_init(&validator, &limits);

    for (;;) {
        hal_fault_point("process_task");
        raw_msg_t m;
        if (os_queue_recv(a->q_raw, &m, 1000)) {
            class_msg_t c;
            c.t_ms = m.t_ms;
            c.valid = 0;
            c.s = last_good;

            if (m.i2c_ok) {
                env_sample_t raw;
                if (bme280_sample_from_burst(&a->dev.calib, m.burst, &raw) == BME280_OK) {
                    valid_result_t v = validator_check(&validator, &raw);
                    if (v == VALID_OK) {
                        last_good = filter_push(&filter, &raw);
                        c.s = last_good;
                        c.valid = 1;
                    } else {
                        app_log_event(a, "sample_rejected", v == VALID_JUMP ? "jump" : "range");
                    }
                }
            }
            if (!c.valid) os_atomic_inc(&a->faults);
            c.faults = a->faults;
            if (os_queue_send_drop_oldest(a->q_class, &c)) os_atomic_inc(&a->drops);
        }
        os_events_set(a->alive, ALIVE_PROCESS);
    }
}
