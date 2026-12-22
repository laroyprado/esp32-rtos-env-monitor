#include <string.h>
#include "minitest.h"
#include "os.h"
#include "os_host.h"

static void test_queue_order_and_timeout(void) {
    os_queue_t *q = os_queue_create(sizeof(int), 3);
    int a = 1, b = 2, out = 0;
    CHECK(os_queue_send(q, &a, 0));
    CHECK(os_queue_send(q, &b, 0));
    CHECK(os_queue_recv(q, &out, 0)); CHECK_EQ(out, 1);
    CHECK(os_queue_recv(q, &out, 0)); CHECK_EQ(out, 2);
    CHECK(!os_queue_recv(q, &out, 20));          /* empty: times out */
}

static void test_queue_full_and_drop_oldest(void) {
    os_queue_t *q = os_queue_create(sizeof(int), 2);
    int v = 1, out = 0;
    os_queue_send(q, &v, 0); v = 2; os_queue_send(q, &v, 0);
    v = 3;
    CHECK(!os_queue_send(q, &v, 10));            /* full: refused after the timeout */
    CHECK(os_queue_send_drop_oldest(q, &v));     /* drops 1, keeps 2 and 3 */
    os_queue_recv(q, &out, 0); CHECK_EQ(out, 2);
    os_queue_recv(q, &out, 0); CHECK_EQ(out, 3);
    CHECK(!os_queue_send_drop_oldest(q, &v));    /* nothing to drop this time */
}

static void test_overwrite_keeps_only_the_latest(void) {
    os_queue_t *q = os_queue_create(sizeof(int), 1);
    int v = 1, out = 0;
    os_queue_overwrite(q, &v); v = 2; os_queue_overwrite(q, &v); v = 3; os_queue_overwrite(q, &v);
    CHECK(os_queue_peek(q, &out)); CHECK_EQ(out, 3);
    CHECK(os_queue_peek(q, &out)); CHECK_EQ(out, 3);   /* peek does not remove */
    CHECK(os_queue_recv(q, &out, 0)); CHECK_EQ(out, 3);
    CHECK(!os_queue_peek(q, &out));
}

static os_mutex_t *g_mutex;
static void holder(void *arg) { (void)arg; os_mutex_lock(g_mutex, OS_WAIT_FOREVER); os_delay_ms(300); os_mutex_unlock(g_mutex); }

static void test_mutex_timeout(void) {
    g_mutex = os_mutex_create();
    os_task_create("holder", holder, NULL, 1, 2048);
    os_delay_ms(50);
    CHECK(!os_mutex_lock(g_mutex, 50));          /* the holder still has it */
    CHECK(os_mutex_lock(g_mutex, 1000));         /* but lets go after 300 ms */
    os_mutex_unlock(g_mutex);
}

static os_task_t *g_waiter; static volatile int g_woke;
static void waiter(void *arg) { (void)arg; g_woke = os_task_notify_wait(2000) ? 1 : 2; }

static void test_notification_wakes_a_task(void) {
    g_woke = 0;
    g_waiter = os_task_create("waiter", waiter, NULL, 1, 2048);
    os_delay_ms(50);
    os_task_notify(g_waiter);
    os_delay_ms(100);
    CHECK_EQ(g_woke, 1);
}

static void test_event_bits(void) {
    os_events_t *e = os_events_create();
    os_events_set(e, 0x1); os_events_set(e, 0x4);
    CHECK_EQ(os_events_take(e), 0x5);
    CHECK_EQ(os_events_take(e), 0);
}

static void test_simulated_time_runs_faster(void) {
    os_host_set_speed(100.0);
    uint32_t t0 = os_now_ms();
    os_delay_ms(5000);                           /* 5 simulated seconds, ~50 ms of real time */
    uint32_t dt = os_now_ms() - t0;
    os_host_set_speed(1.0);
    CHECK(dt >= 4900 && dt < 7000);
}

int main(void) {
    RUN(test_queue_order_and_timeout);
    RUN(test_queue_full_and_drop_oldest);
    RUN(test_overwrite_keeps_only_the_latest);
    RUN(test_mutex_timeout);
    RUN(test_notification_wakes_a_task);
    RUN(test_event_bits);
    RUN(test_simulated_time_runs_faster);
    return TEST_REPORT();
}
