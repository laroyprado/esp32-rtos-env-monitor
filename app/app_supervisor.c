/* The supervisor: feeds the watchdog only while every task proves it is alive. */
#include "app.h"

static const char *task_name(uint32_t bit) {
    switch (bit) {
    case ALIVE_SENSOR:  return "sensor_task";
    case ALIVE_PROCESS: return "process_task";
    case ALIVE_ALARM:   return "alarm_task";
    case ALIVE_DISPLAY: return "display_task";
    case ALIVE_LOGGER:  return "logger_task";
    default:            return "unknown";
    }
}

void app_supervisor_task(void *arg) {
    app_t *a = (app_t *)arg;
    uint32_t seen = 0;
    uint32_t last_ok = os_now_ms();
    int reset_requested = 0;

    for (;;) {
        os_delay_ms(SUPERVISOR_PERIOD_MS);
        seen |= os_events_take(a->alive);          /* bits collected since the last check */
        uint32_t now = os_now_ms();

        if ((seen & ALIVE_ALL) == ALIVE_ALL) {
            hal_wdt_feed();
            seen = 0;
            last_ok = now;
        } else if (now - last_ok > WATCHDOG_TIMEOUT_MS && !reset_requested) {
            /* Say which task is stuck, then simply stop feeding the watchdog. */
            for (uint32_t bit = 1; bit & ALIVE_ALL; bit <<= 1)
                if (!(seen & bit)) app_log_event(a, "task_stalled", task_name(bit));
            hal_wdt_expect_reset("task_stalled");
            reset_requested = 1;
        }
    }
}
