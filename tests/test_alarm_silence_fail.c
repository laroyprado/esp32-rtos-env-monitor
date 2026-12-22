#include <string.h>
#include "minitest.h"
#include "alarm_sm.h"

static env_sample_t at(int32_t t, uint32_t h) { env_sample_t s = {t, h, 101300}; return s; }
static alarm_sm_t make(void) { alarm_sm_t sm; alarm_config_t c = alarm_default_config(); alarm_sm_init(&sm, &c); return sm; }

static void test_button_silences_an_alarm(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3600, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    CHECK_EQ(alarm_sm_output(&sm).buzzer, 1);
    alarm_sm_on_button(&sm);
    CHECK_EQ(sm.state, ALARM_SILENCED);
    alarm_output_t o = alarm_sm_output(&sm);
    CHECK_EQ(o.buzzer, 0);
    CHECK_EQ(o.led, LED_FAST);          /* the light stays on */
}

static void test_button_does_nothing_without_an_alarm(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3100, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    alarm_sm_on_button(&sm);
    CHECK_EQ(sm.state, ALARM_WARN);
}

static void test_silence_holds_while_the_alarm_lasts(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3600, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    alarm_sm_on_button(&sm);
    s = at(3700, 5000);                                    /* +1 C: still silenced */
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_SILENCED);
}

static void test_silence_ends_when_it_gets_worse(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3600, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    alarm_sm_on_button(&sm);
    s = at(3800, 5000);                                    /* +2 C */
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_ALARM);
}

static void test_silence_ends_when_it_goes_away(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(3600, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    alarm_sm_on_button(&sm);
    s = at(3000, 5000);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_WARN);
    s = at(2000, 5000);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_NORMAL);
}

static void test_three_invalid_readings_mean_sensor_failure(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(2000, 5000);
    alarm_sm_on_sample(&sm, &s, 1);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 0), ALARM_NORMAL);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 0), ALARM_NORMAL);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 0), ALARM_SENSOR_FAIL);
    alarm_output_t o = alarm_sm_output(&sm);
    CHECK_EQ(o.led, LED_FAIL);
}

static void test_a_valid_reading_resets_the_invalid_count(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(2000, 5000);
    alarm_sm_on_sample(&sm, &s, 0);
    alarm_sm_on_sample(&sm, &s, 0);
    alarm_sm_on_sample(&sm, &s, 1);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 0), ALARM_NORMAL);
}

static void test_failure_cannot_be_silenced(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(2000, 5000);
    for (int i = 0; i < 3; i++) alarm_sm_on_sample(&sm, &s, 0);
    alarm_sm_on_button(&sm);
    CHECK_EQ(sm.state, ALARM_SENSOR_FAIL);
}

static void test_recovery_needs_three_valid_readings(void) {
    alarm_sm_t sm = make(); env_sample_t s = at(2000, 5000);
    for (int i = 0; i < 3; i++) alarm_sm_on_sample(&sm, &s, 0);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_SENSOR_FAIL);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_SENSOR_FAIL);
    CHECK_EQ(alarm_sm_on_sample(&sm, &s, 1), ALARM_NORMAL);
}

static void test_recovery_into_an_alarm(void) {
    alarm_sm_t sm = make(); env_sample_t hot = at(3700, 5000);
    for (int i = 0; i < 3; i++) alarm_sm_on_sample(&sm, &hot, 0);
    alarm_sm_on_sample(&sm, &hot, 1);
    alarm_sm_on_sample(&sm, &hot, 1);
    CHECK_EQ(alarm_sm_on_sample(&sm, &hot, 1), ALARM_ALARM);   /* the room is still hot */
}

static void test_state_names(void) {
    CHECK_STR(alarm_state_name(ALARM_NORMAL), "normal");
    CHECK_STR(alarm_state_name(ALARM_SENSOR_FAIL), "sensor_fail");
}

int main(void) {
    RUN(test_button_silences_an_alarm);
    RUN(test_button_does_nothing_without_an_alarm);
    RUN(test_silence_holds_while_the_alarm_lasts);
    RUN(test_silence_ends_when_it_gets_worse);
    RUN(test_silence_ends_when_it_goes_away);
    RUN(test_three_invalid_readings_mean_sensor_failure);
    RUN(test_a_valid_reading_resets_the_invalid_count);
    RUN(test_failure_cannot_be_silenced);
    RUN(test_recovery_needs_three_valid_readings);
    RUN(test_recovery_into_an_alarm);
    RUN(test_state_names);
    return TEST_REPORT();
}
