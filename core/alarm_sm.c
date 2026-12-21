#include "alarm_sm.h"

alarm_config_t alarm_default_config(void) {
    alarm_config_t c;
    c.temp.warn = 3000; c.temp.alarm = 3500; c.temp.hyst = 100;
    c.hum.warn = 7500;  c.hum.alarm = 8500;  c.hum.hyst = 300;
    c.silence_rearm_temp = 200;
    c.fail_after_invalid = 3;
    c.recover_after_valid = 3;
    return c;
}

void alarm_sm_init(alarm_sm_t *sm, const alarm_config_t *cfg) {
    sm->cfg = *cfg;
    sm->temp_level = sm->hum_level = sm->state = ALARM_NORMAL;
    sm->invalid_run = sm->valid_run = 0;
    sm->silenced_at_temp = 0;
    sm->last_temp_c100 = 0;
}

/* Up when the limit is reached, down only after the value is `hyst` below it. */
static alarm_state_t level_step(alarm_state_t cur, int32_t v, const threshold_t *t) {
    if (v >= t->alarm) return ALARM_ALARM;
    if (cur == ALARM_ALARM) {
        if (v >= t->alarm - t->hyst) return ALARM_ALARM;
        cur = ALARM_WARN;
    }
    if (v >= t->warn) return ALARM_WARN;
    if (cur == ALARM_WARN && v >= t->warn - t->hyst) return ALARM_WARN;
    return ALARM_NORMAL;
}

alarm_state_t alarm_sm_on_sample(alarm_sm_t *sm, const env_sample_t *s, int valid) {
    if (!valid) {
        sm->valid_run = 0;
        if (++sm->invalid_run >= sm->cfg.fail_after_invalid) {
            sm->state = ALARM_SENSOR_FAIL;
            sm->temp_level = sm->hum_level = ALARM_NORMAL;
        }
        return sm->state;
    }
    sm->invalid_run = 0;
    sm->last_temp_c100 = s->temp_c100;

    if (sm->state == ALARM_SENSOR_FAIL) {
        if (++sm->valid_run < sm->cfg.recover_after_valid) return sm->state;
        sm->valid_run = 0;
        sm->state = ALARM_NORMAL;               /* levels were reset when the failure began */
    }

    sm->temp_level = level_step(sm->temp_level, s->temp_c100, &sm->cfg.temp);
    sm->hum_level  = level_step(sm->hum_level, (int32_t)s->hum_pct100, &sm->cfg.hum);
    alarm_state_t level = sm->temp_level > sm->hum_level ? sm->temp_level : sm->hum_level;

    if (sm->state == ALARM_SILENCED) {
        if (level < ALARM_ALARM) { sm->state = level; return sm->state; }          /* it went away */
        if (s->temp_c100 >= sm->silenced_at_temp + sm->cfg.silence_rearm_temp) {   /* it got worse */
            sm->state = ALARM_ALARM;
        }
        return sm->state;
    }
    sm->state = level;
    return sm->state;
}

void alarm_sm_on_button(alarm_sm_t *sm) {
    if (sm->state != ALARM_ALARM) return;       /* nothing to silence; a failure is never silenced */
    sm->state = ALARM_SILENCED;
    /* Remember where the temperature was so a further rise can bring the alarm back. */
    sm->silenced_at_temp = sm->last_temp_c100;
}

alarm_output_t alarm_sm_output(const alarm_sm_t *sm) {
    alarm_output_t o = { sm->state, LED_OFF, 0 };
    switch (sm->state) {
    case ALARM_WARN:        o.led = LED_SLOW; break;
    case ALARM_ALARM:       o.led = LED_FAST; o.buzzer = 1; break;
    case ALARM_SILENCED:    o.led = LED_FAST; break;
    case ALARM_SENSOR_FAIL: o.led = LED_FAIL; break;
    default: break;
    }
    return o;
}

const char *alarm_state_name(alarm_state_t s) {
    switch (s) {
    case ALARM_NORMAL:      return "normal";
    case ALARM_WARN:        return "warn";
    case ALARM_ALARM:       return "alarm";
    case ALARM_SILENCED:    return "silenced";
    case ALARM_SENSOR_FAIL: return "sensor_fail";
    }
    return "unknown";
}
