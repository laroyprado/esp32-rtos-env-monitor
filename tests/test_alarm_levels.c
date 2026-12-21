#include "minitest.h"
#include "alarm_sm.h"

static env_sample_t at(int32_t t, uint32_t h) { env_sample_t s = {t, h, 101300}; return s; }

static alarm_sm_t make(void) { alarm_sm_t sm; alarm_config_t c = alarm_default_config(); alarm_sm_init(&sm, &c); return sm; }

static void test_climb_through_levels(void) {
    alarm_sm_t sm = make(); env_sample_t s;
    s = at(2500, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_NORMAL);
    s = at(3000, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_WARN);
    s = at(3500, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);
}

static void test_hysteresis_on_the_way_down(void) {
    alarm_sm_t sm = make(); env_sample_t s;
    s = at(3600, 5000); alarm_sm_on_sample(&sm, &s, 1);
    s = at(3450, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);  /* inside 1 C band */
    s = at(3399, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_WARN);
    s = at(2950, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_WARN);   /* inside warn band */
    s = at(2899, 5000); CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_NORMAL);
}

static void test_no_flapping_around_the_limit(void) {
    alarm_sm_t sm = make(); env_sample_t s; int changes = 0; alarm_state_t last = ALARM_NORMAL;
    int32_t wobble[] = {3000, 2990, 3010, 2995, 3005, 2992, 3001};
    for (int i = 0; i < 7; i++) {
        s = at(wobble[i], 5000);
        alarm_state_t st = alarm_sm_on_sample(&sm, &s, 1);
        if (st != last) { changes++; last = st; }
    }
    CHECK_EQ(changes, 1);   /* NORMAL -> WARN once, then it stays */
}

static void test_humidity_alone_can_alarm(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(2000, 8600);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);
}

static void test_worst_quantity_wins(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3100, 8600);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);
    s = at(3600, 5000);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);
}

static void test_outputs(void) {
    alarm_sm_t sm = make(); env_sample_t s;
    alarm_output_t o = alarm_sm_output(&sm);
    CHECK_EQ(o.led, LED_OFF); CHECK_EQ(o.buzzer, 0);
    s = at(3100, 5000); alarm_sm_on_sample(&sm, &s, 1); o = alarm_sm_output(&sm);
    CHECK_EQ(o.led, LED_SLOW); CHECK_EQ(o.buzzer, 0);
    s = at(3600, 5000); alarm_sm_on_sample(&sm, &s, 1); o = alarm_sm_output(&sm);
    CHECK_EQ(o.led, LED_FAST); CHECK_EQ(o.buzzer, 1);
}

int main(void) {
    RUN(test_climb_through_levels);
    RUN(test_hysteresis_on_the_way_down);
    RUN(test_no_flapping_around_the_limit);
    RUN(test_humidity_alone_can_alarm);
    RUN(test_worst_quantity_wins);
    RUN(test_outputs);
    return TEST_REPORT();
}
