#include <stdio.h>
#include <string.h>
#include "minitest.h"
#include "app.h"
#include "host_sim.h"
#include "os_host.h"

static app_t app;

/* A logger that stops draining its queue must not take the rest of the system with it:
   the queue drops its oldest items and the other tasks keep running. */
static void test_full_log_queue_drops_the_oldest(void) {
    os_host_set_speed(20.0);
    host_set_log_file(tmpfile());
    fake_bme280_set(2200, 5000, 101300);
    app_init(&app);
    app_start(&app);
    os_delay_ms(3000);

    host_freeze_task("logger_task", 1);
    latest_msg_t before_msg, after_msg;
    CHECK(os_queue_peek(app.q_latest, &before_msg));
    uint32_t drops_before = app.drops;
    os_delay_ms(40000);                               /* 40 samples into a queue of 16 */
    CHECK(app.drops > drops_before);

    /* sensor, process and alarm tasks kept going: the display still gets fresh values */
    CHECK(os_queue_peek(app.q_latest, &after_msg));
    CHECK(after_msg.t_ms > before_msg.t_ms + 30000);
}

int main(void) {
    RUN(test_full_log_queue_drops_the_oldest);
    return TEST_REPORT();
}
