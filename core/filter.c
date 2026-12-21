#include "filter.h"

void filter_init(avg_filter_t *f, int window) {
    if (window < 1) window = 1;
    if (window > FILTER_MAX_WINDOW) window = FILTER_MAX_WINDOW;
    f->window = window;
    filter_reset(f);
}

void filter_reset(avg_filter_t *f) {
    f->count = 0;
    f->head = 0;
}

static int32_t div_round(int64_t sum, int n) {
    return (int32_t)(sum >= 0 ? (sum + n / 2) / n : (sum - n / 2) / n);
}

env_sample_t filter_push(avg_filter_t *f, const env_sample_t *s) {
    f->buf[f->head] = *s;
    f->head = (f->head + 1) % f->window;
    if (f->count < f->window) f->count++;

    int64_t t = 0, h = 0, p = 0;
    for (int i = 0; i < f->count; i++) {
        t += f->buf[i].temp_c100;
        h += f->buf[i].hum_pct100;
        p += f->buf[i].press_pa;
    }
    env_sample_t out;
    out.temp_c100  = div_round(t, f->count);
    out.hum_pct100 = (uint32_t)div_round(h, f->count);
    out.press_pa   = (uint32_t)div_round(p, f->count);
    return out;
}
