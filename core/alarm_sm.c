#include "alarm_sm.h"

alarm_config_t alarm_default_config(void) {
    alarm_config_t c;
    c.temp.warn = 3000; c.temp.alarm = 3500; c.temp.hyst = 100;
    c.hum.warn = 7500;  c.hum.alarm = 8500;  c.hum.hyst = 300;
    return c;
}

void alarm_sm_init(alarm_sm_t *sm, const alarm_config_t *cfg) {
    sm->cfg = *cfg;
    sm->temp_level = sm->hum_level = sm->state = ALARM_NORMAL;
}

/* Up when the limit is reached, down only after the value is `hyst` below it. */
static alarm_state_t level_step(alarm_state_t cur, int32_t v, const threshold_t *t) {
    if (v >= t->alarm) return ALARM_ALARM;
    if (cur == ALARM_ALARM) {
        if (v >= t->alarm - t->hyst) return ALARM_ALARM;
        cur = ALARM_WARN;                      /* left the alarm band, check the warning band */
    }
    if (v >= t->warn) return ALARM_WARN;
    if (cur == ALARM_WARN && v >= t->warn - t->hyst) return ALARM_WARN;
    return ALARM_NORMAL;
}

alarm_state_t alarm_sm_on_sample(alarm_sm_t *sm, const env_sample_t *s) {
    sm->temp_level = level_step(sm->temp_level, s->temp_c100, &sm->cfg.temp);
    sm->hum_level  = level_step(sm->hum_level, (int32_t)s->hum_pct100, &sm->cfg.hum);
    sm->state = sm->temp_level > sm->hum_level ? sm->temp_level : sm->hum_level;
    return sm->state;
}

alarm_output_t alarm_sm_output(const alarm_sm_t *sm) {
    alarm_output_t o = { sm->state, LED_OFF, 0 };
    if (sm->state == ALARM_WARN)  o.led = LED_SLOW;
    if (sm->state == ALARM_ALARM) { o.led = LED_FAST; o.buzzer = 1; }
    return o;
}
