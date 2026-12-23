#include <stdio.h>
#include <string.h>
#include "minitest.h"
#include "app.h"
#include "host_sim.h"
#include "os_host.h"

static app_t app;
static FILE *logf;

static int log_contains(const char *needle) {
    char buf[16384]; fflush(logf); rewind(logf);
    size_t n = fread(buf, 1, sizeof buf - 1, logf); buf[n] = 0;
    fseek(logf, 0, SEEK_END);
    return strstr(buf, needle) != NULL;
}

static void test_healthy_system_feeds_the_watchdog(void) {
    os_host_set_speed(20.0);
    logf = tmpfile(); host_set_log_file(logf);
    fake_bme280_set(2200, 5000, 101300);
    app_init(&app);
    app_start(&app);
    os_delay_ms(10000);
    CHECK(host_wdt_feeds() >= 5);
    CHECK_EQ(host_reset_requested(), 0);
}

static void test_a_stuck_task_stops_the_feeding(void) {
    host_freeze_task("logger_task", 1);
    uint32_t feeds = host_wdt_feeds();
    os_delay_ms(8000);                              /* more than the 3 s deadline */
    CHECK_EQ(host_reset_requested(), 1);
    CHECK_STR(host_reset_reason(), "task_stalled");
    CHECK(host_wdt_feeds() <= feeds + 3);           /* feeding stopped, up to a few late ones */
}

int main(void) {
    RUN(test_healthy_system_feeds_the_watchdog);
    RUN(test_a_stuck_task_stops_the_feeding);
    return TEST_REPORT();
}
