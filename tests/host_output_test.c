#include <stdio.h>
#include <string.h>
#include "minitest.h"
#include "app.h"
#include "host_sim.h"
#include "os_host.h"

/* Wait (in simulated time) until `cond` holds. The host threads are not real-time, so the
   tests poll instead of sleeping for a fixed time. */
#define WAIT_FOR(cond, ms) do { uint32_t t0_ = os_now_ms(); \
    while (!(cond) && os_now_ms() - t0_ < (ms)) os_delay_ms(20); } while (0)

static app_t app;
static FILE *logf;

static void feed(int32_t temp_c100, int valid) {
    class_msg_t c = { os_now_ms(), { temp_c100, 5000, 101300 }, (uint8_t)valid, 0 };
    os_queue_send(app.q_class, &c, 1000);
}

static int log_contains(const char *needle) {
    char buf[8192]; fflush(logf); rewind(logf);
    size_t n = fread(buf, 1, sizeof buf - 1, logf); buf[n] = 0;
    fseek(logf, 0, SEEK_END);
    return strstr(buf, needle) != NULL;
}

static void test_alarm_buzzer_silence_and_log(void) {
    os_host_set_speed(20.0);
    logf = tmpfile(); host_set_log_file(logf);
    app_init(&app);
    app.alarm_task = os_task_create("alarm_task", app_alarm_task, &app, PRIO_ALARM, 4096);
    os_task_create("logger_task", app_logger_task, &app, PRIO_LOGGER, 4096);
    os_task_create("display_task", app_display_task, &app, PRIO_DISPLAY, 4096);

    feed(2400, 1);
    WAIT_FOR(log_contains("\"state\":\"normal\""), 5000);
    CHECK(log_contains("\"state\":\"normal\""));
    CHECK_EQ(host_buzzer(), 0);

    feed(3600, 1);
    WAIT_FOR(host_buzzer() == 1, 5000);
    CHECK_EQ(host_buzzer(), 1);
    WAIT_FOR(log_contains("\"state\":\"alarm\""), 5000);
    CHECK(log_contains("\"state\":\"alarm\""));
    WAIT_FOR(log_contains("\"event\":\"state_change\",\"detail\":\"alarm\""), 5000);
    CHECK(log_contains("\"event\":\"state_change\",\"detail\":\"alarm\""));

    os_task_notify(app.alarm_task);              /* the button */
    WAIT_FOR(host_buzzer() == 0, 5000);
    CHECK_EQ(host_buzzer(), 0);
    WAIT_FOR(log_contains("\"detail\":\"silenced\""), 5000);
    CHECK(log_contains("\"detail\":\"silenced\""));
}

static void test_display_draws_the_latest_value(void) {
    uint32_t before = host_display_draws();
    WAIT_FOR(host_display_draws() > before + 2, 10000);
    CHECK(host_display_draws() > before + 2);
}

static void test_three_bad_readings_light_the_failure_pattern(void) {
    for (int i = 0; i < 3; i++) feed(2400, 0);
    WAIT_FOR(log_contains("\"detail\":\"sensor_fail\""), 5000);
    CHECK(log_contains("\"detail\":\"sensor_fail\""));
    CHECK_EQ(host_buzzer(), 0);
}

int main(void) {
    RUN(test_alarm_buzzer_silence_and_log);
    RUN(test_display_draws_the_latest_value);
    RUN(test_three_bad_readings_light_the_failure_pattern);
    return TEST_REPORT();
}
