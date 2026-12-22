#include <string.h>
#include "app.h"

void app_init(app_t *a) {
    memset(a, 0, sizeof *a);
    a->q_raw    = os_queue_create(sizeof(raw_msg_t), 4);
    a->q_class  = os_queue_create(sizeof(class_msg_t), 4);
    a->q_latest = os_queue_create(sizeof(latest_msg_t), 1);   /* one slot, overwritten */
    a->q_log    = os_queue_create(sizeof(log_msg_t), 16);
    a->i2c      = os_mutex_create();
    a->alive    = os_events_create();
    a->alarm_cfg = alarm_default_config();
}

void app_log_event(app_t *a, const char *event, const char *detail) {
    log_msg_t m;
    memset(&m, 0, sizeof m);
    m.t_ms = os_now_ms();
    m.kind = LOG_EVENT;
    strncpy(m.event, event, sizeof m.event - 1);
    if (detail) strncpy(m.detail, detail, sizeof m.detail - 1);
    if (os_queue_send_drop_oldest(a->q_log, &m)) os_atomic_inc(&a->drops);
}
