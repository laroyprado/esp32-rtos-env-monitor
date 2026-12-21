#include "minitest.h"
#include "filter.h"

static env_sample_t mk(int32_t t, uint32_t h, uint32_t p) { env_sample_t s = {t, h, p}; return s; }

static void test_average_while_filling(void) {
    avg_filter_t f; filter_init(&f, 5);
    env_sample_t s = mk(1000, 5000, 100000), o;
    o = filter_push(&f, &s);
    CHECK_EQ(o.temp_c100, 1000);
    s = mk(2000, 6000, 100010);
    o = filter_push(&f, &s);
    CHECK_EQ(o.temp_c100, 1500);
    CHECK_EQ(o.hum_pct100, 5500);
    CHECK_EQ(o.press_pa, 100005);
}

static void test_window_slides(void) {
    avg_filter_t f; filter_init(&f, 3);
    env_sample_t o;
    for (int i = 1; i <= 6; i++) { env_sample_t s = mk(i * 100, 5000, 100000); o = filter_push(&f, &s); }
    CHECK_EQ(o.temp_c100, 500);   /* average of 400, 500, 600 */
}

static void test_negative_temperatures_round_symmetrically(void) {
    avg_filter_t f; filter_init(&f, 2);
    env_sample_t a = mk(-1001, 0, 100000), b = mk(-1000, 0, 100000), o;
    filter_push(&f, &a);
    o = filter_push(&f, &b);
    CHECK_EQ(o.temp_c100, -1001);  /* -1000.5 rounds away from zero */
}

static void test_reset(void) {
    avg_filter_t f; filter_init(&f, 4);
    env_sample_t a = mk(5000, 5000, 100000), b = mk(1000, 5000, 100000), o;
    filter_push(&f, &a);
    filter_reset(&f);
    o = filter_push(&f, &b);
    CHECK_EQ(o.temp_c100, 1000);
}

static void test_window_is_clamped(void) {
    avg_filter_t f; filter_init(&f, 999);
    CHECK_EQ(f.window, FILTER_MAX_WINDOW);
    filter_init(&f, 0);
    CHECK_EQ(f.window, 1);
}

int main(void) {
    RUN(test_average_while_filling);
    RUN(test_window_slides);
    RUN(test_negative_temperatures_round_symmetrically);
    RUN(test_reset);
    RUN(test_window_is_clamped);
    return TEST_REPORT();
}
