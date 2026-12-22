/* The tasks that act on the classified readings: alarm, display and logger. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "can_frame.h"
#include "json_out.h"

/* LED patterns are a function of time, so the task can recompute them on every loop. */
static int led_level(led_pattern_t p, uint32_t now_ms) {
    switch (p) {
    case LED_ON:   return 1;
    case LED_SLOW: return (now_ms % 1000) < 500;                  /* 1 Hz */
    case LED_FAST: return (now_ms % 200) < 100;                   /* 5 Hz */
    case LED_FAIL: { uint32_t t = now_ms % 1000;                  /* two short flashes a second */
                     return t < 100 || (t >= 200 && t < 300); }
    default:       return 0;
    }
}

void app_alarm_task(void *arg) {
    app_t *a = (app_t *)arg;
    alarm_sm_t sm;
    alarm_sm_init(&sm, &a->alarm_cfg);

    for (;;) {
        hal_fault_point("alarm_task");
        class_msg_t c;

        if (os_queue_recv(a->q_class, &c, 100)) {
            alarm_state_t before = sm.state;
            alarm_sm_on_sample(&sm, &c.s, c.valid);
            if (sm.state != before) app_log_event(a, "state_change", alarm_state_name(sm.state));

            latest_msg_t l = { c.t_ms, c.s, (uint8_t)sm.state, c.valid };
            os_queue_overwrite(a->q_latest, &l);

            log_msg_t m;
            memset(&m, 0, sizeof m);
            m.t_ms = c.t_ms; m.kind = LOG_SAMPLE; m.s = c.s; m.state = (uint8_t)sm.state; m.faults = c.faults;
            if (os_queue_send_drop_oldest(a->q_log, &m)) os_atomic_inc(&a->drops);

            can_frame_t f;
            can_pack_env(&f, &c.s, (uint8_t)sm.state, c.faults);
            hal_can_send(f.id, f.data, f.len, c.t_ms);
        }

        if (os_task_notify_wait(OS_NO_WAIT)) {                    /* the button */
            alarm_state_t before = sm.state;
            alarm_sm_on_button(&sm);
            if (sm.state != before) app_log_event(a, "state_change", alarm_state_name(sm.state));
        }

        alarm_output_t o = alarm_sm_output(&sm);
        hal_led_set(led_level(o.led, os_now_ms()));
        hal_buzzer_set(o.buzzer);
        os_events_set(a->alive, ALIVE_ALARM);
    }
}

void app_display_task(void *arg) {
    app_t *a = (app_t *)arg;
    uint32_t next = os_now_ms();

    for (;;) {
        hal_fault_point("display_task");
        latest_msg_t l;
        if (os_queue_peek(a->q_latest, &l)) {
            char l1[48], l2[32], l3[24];
            int32_t t = l.s.temp_c100;
            snprintf(l1, sizeof l1, "%s%d.%d C  %u %%", t < 0 ? "-" : "", (int)((t < 0 ? -t : t) / 100),
                     (int)(((t < 0 ? -t : t) % 100) / 10), (unsigned)((l.s.hum_pct100 + 50) / 100));
            snprintf(l2, sizeof l2, "%u.%u hPa", (unsigned)(l.s.press_pa / 100), (unsigned)((l.s.press_pa % 100) / 10));
            snprintf(l3, sizeof l3, "%s", alarm_state_name((alarm_state_t)l.state));

            if (os_mutex_lock(a->i2c, I2C_LOCK_TIMEOUT_MS)) {
                hal_display_draw(l1, l2, l3);
                os_mutex_unlock(a->i2c);
            } else {                                              /* carry on without the screen */
                os_atomic_inc(&a->faults);
                app_log_event(a, "mutex_timeout", "display_task");
            }
        }
        os_events_set(a->alive, ALIVE_DISPLAY);

        next += DISPLAY_PERIOD_MS;
        uint32_t now = os_now_ms();
        if ((int32_t)(next - now) > 0) os_delay_ms(next - now); else next = now;
    }
}

void app_logger_task(void *arg) {
    app_t *a = (app_t *)arg;
    for (;;) {
        hal_fault_point("logger_task");
        log_msg_t m;
        if (os_queue_recv(a->q_log, &m, 1000)) {
            char line[200];
            size_t n;
            if (m.kind == LOG_SAMPLE)
                n = json_format_sample(line, sizeof line, m.t_ms / 1000, &m.s,
                                       alarm_state_name((alarm_state_t)m.state), m.faults);
            else
                n = json_format_event(line, sizeof line, m.t_ms / 1000, m.event, m.detail[0] ? m.detail : NULL);
            if (n) hal_log_line(line);
        }
        os_events_set(a->alive, ALIVE_LOGGER);
    }
}
