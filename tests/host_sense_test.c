#include "minitest.h"
#include "app.h"
#include "host_sim.h"
#include "os_host.h"

static app_t app;

static int wait_class(class_msg_t *c, uint32_t timeout_ms) { return os_queue_recv(app.q_class, c, timeout_ms); }

static void test_sensor_and_process_tasks(void) {
    class_msg_t c;
    os_host_set_speed(20.0);
    app_init(&app);
    fake_bme280_set(2400, 5000, 101300);
    os_task_create("sensor_task", app_sensor_task, &app, PRIO_SENSOR, 4096);
    os_task_create("process_task", app_process_task, &app, PRIO_PROCESS, 4096);

    CHECK(wait_class(&c, 5000));
    CHECK_EQ(c.valid, 1);
    CHECK_NEAR(c.s.temp_c100, 2400, 5);
    CHECK_NEAR(c.s.press_pa, 101300, 5);

    /* the average follows a slow change, it does not jump */
    fake_bme280_set(2600, 5000, 101300);
    for (int i = 0; i < 3; i++) CHECK(wait_class(&c, 5000));
    CHECK(c.s.temp_c100 > 2400 && c.s.temp_c100 < 2600);
}

static void test_loose_wire_produces_invalid_samples(void) {
    class_msg_t c;
    while (os_queue_recv(app.q_class, &c, 0)) {}
    uint32_t before = app.faults;
    fake_bme280_set_nack(1);
    CHECK(wait_class(&c, 5000));
    CHECK(wait_class(&c, 5000));
    CHECK_EQ(c.valid, 0);
    CHECK(app.faults > before);
    fake_bme280_set_nack(0);
}

static void test_impossible_jump_is_rejected(void) {
    class_msg_t c;
    for (int i = 0; i < 6; i++) wait_class(&c, 5000);       /* settle after the wire came back */
    while (os_queue_recv(app.q_class, &c, 0)) {}
    fake_bme280_set(6000, 5000, 101300);                    /* +30 C in one second */
    CHECK(wait_class(&c, 5000));
    CHECK(wait_class(&c, 5000));
    CHECK_EQ(c.valid, 0);
}

static void test_liveness_bits_are_set(void) {
    os_delay_ms(1500);
    uint32_t bits = os_events_take(app.alive);
    CHECK((bits & ALIVE_SENSOR) != 0);
    CHECK((bits & ALIVE_PROCESS) != 0);
}

int main(void) {
    RUN(test_sensor_and_process_tasks);
    RUN(test_loose_wire_produces_invalid_samples);
    RUN(test_impossible_jump_is_rejected);
    RUN(test_liveness_bits_are_set);
    return TEST_REPORT();
}
