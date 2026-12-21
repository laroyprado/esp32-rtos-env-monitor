#include "validate.h"

valid_limits_t valid_default_limits(void) {
    valid_limits_t l;
    l.temp_min_c100 = -4000;  l.temp_max_c100 = 8500;
    l.hum_max_pct100 = 10000;
    l.press_min_pa = 30000;   l.press_max_pa = 110000;
    l.max_jump_temp_c100 = 1000;   /* 10 C between two samples */
    l.max_jump_hum_pct100 = 3000;  /* 30 % */
    l.max_jump_press_pa = 2000;    /* 20 hPa */
    return l;
}

void validator_init(validator_t *v, const valid_limits_t *lim) {
    v->lim = *lim;
    v->have_last = 0;
}

static int32_t absdiff(int32_t a, int32_t b) { return a > b ? a - b : b - a; }

valid_result_t validator_check(validator_t *v, const env_sample_t *s) {
    const valid_limits_t *l = &v->lim;
    if (s->temp_c100 < l->temp_min_c100 || s->temp_c100 > l->temp_max_c100) return VALID_OUT_OF_RANGE;
    if (s->hum_pct100 > l->hum_max_pct100) return VALID_OUT_OF_RANGE;
    if (s->press_pa < l->press_min_pa || s->press_pa > l->press_max_pa) return VALID_OUT_OF_RANGE;

    if (v->have_last) {
        if (absdiff(s->temp_c100, v->last.temp_c100) > l->max_jump_temp_c100) return VALID_JUMP;
        if (absdiff((int32_t)s->hum_pct100, (int32_t)v->last.hum_pct100) > l->max_jump_hum_pct100) return VALID_JUMP;
        if (absdiff((int32_t)s->press_pa, (int32_t)v->last.press_pa) > l->max_jump_press_pa) return VALID_JUMP;
    }
    v->last = *s;
    v->have_last = 1;
    return VALID_OK;
}
