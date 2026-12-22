#ifndef APP_H
#define APP_H
#include <stdint.h>
#include "os.h"
#include "hal.h"
#include "env_types.h"
#include "alarm_sm.h"
#include "bme280.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Liveness bits: each task sets its own bit once per cycle. */
#define ALIVE_SENSOR   (1u << 0)
#define ALIVE_PROCESS  (1u << 1)
#define ALIVE_ALARM    (1u << 2)
#define ALIVE_DISPLAY  (1u << 3)
#define ALIVE_LOGGER   (1u << 4)
#define ALIVE_ALL      0x1Fu

#define SENSOR_PERIOD_MS     1000
#define DISPLAY_PERIOD_MS    500
#define SUPERVISOR_PERIOD_MS 500
#define WATCHDOG_TIMEOUT_MS  3000
#define I2C_LOCK_TIMEOUT_MS  200
#define FILTER_WINDOW        5

/* task priorities (higher number = higher priority) */
#define PRIO_SUPERVISOR 6
#define PRIO_SENSOR     5
#define PRIO_PROCESS    4
#define PRIO_ALARM      3
#define PRIO_DISPLAY    2
#define PRIO_LOGGER     1

typedef struct { uint32_t t_ms; uint8_t i2c_ok; uint8_t burst[8]; } raw_msg_t;
typedef struct { uint32_t t_ms; env_sample_t s; uint8_t valid; uint32_t faults; } class_msg_t;
typedef struct { uint32_t t_ms; env_sample_t s; uint8_t state; uint8_t valid; } latest_msg_t;

typedef enum { LOG_SAMPLE = 0, LOG_EVENT } log_kind_t;
typedef struct {
    uint32_t t_ms;
    uint8_t kind;                 /* log_kind_t */
    env_sample_t s;               /* LOG_SAMPLE */
    uint8_t state;
    uint32_t faults;
    char event[24];               /* LOG_EVENT */
    char detail[24];
} log_msg_t;

typedef struct app {
    os_queue_t *q_raw, *q_class, *q_latest, *q_log;
    os_mutex_t *i2c;              /* the I2C bus: sensor and display share it */
    os_events_t *alive;
    os_task_t *alarm_task;        /* target of the button notification */

    bme280_dev_t dev;
    volatile int dev_ready;
    int last_init_err;

    alarm_config_t alarm_cfg;
    volatile uint32_t faults;     /* everything that went wrong, shown in the JSON and on CAN */
    volatile uint32_t drops;      /* queue items thrown away */
} app_t;

void app_init(app_t *a);          /* creates queues, mutex and event bits (no tasks yet) */
void app_start(app_t *a);         /* creates all the tasks */
void app_button_pressed(app_t *a);/* called from the button interrupt handler */

/* Queue an event line for the logger (never blocks). */
void app_log_event(app_t *a, const char *event, const char *detail);

void app_sensor_task(void *arg);
void app_process_task(void *arg);
void app_alarm_task(void *arg);
void app_display_task(void *arg);
void app_logger_task(void *arg);
void app_supervisor_task(void *arg);

#ifdef __cplusplus
}
#endif

#endif
