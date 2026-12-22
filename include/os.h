/* Minimal RTOS abstraction. The ESP32 port maps it to FreeRTOS, the host port to std::thread.
   The task code in app/ only uses this header, so the same code runs in both places. */
#ifndef OS_H
#define OS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OS_WAIT_FOREVER 0xFFFFFFFFu
#define OS_NO_WAIT 0u

typedef struct os_queue  os_queue_t;
typedef struct os_mutex  os_mutex_t;
typedef struct os_events os_events_t;
typedef struct os_task   os_task_t;
typedef void (*os_task_fn)(void *arg);

/* time (milliseconds since start) */
uint32_t os_now_ms(void);
void     os_delay_ms(uint32_t ms);

/* queues copy fixed-size items */
os_queue_t *os_queue_create(size_t item_size, size_t length);
bool os_queue_send(os_queue_t *q, const void *item, uint32_t timeout_ms);
/* If the queue is full the oldest item is thrown away. Returns true when something was dropped. */
bool os_queue_send_drop_oldest(os_queue_t *q, const void *item);
/* For queues of length 1: replace the stored item. */
void os_queue_overwrite(os_queue_t *q, const void *item);
bool os_queue_recv(os_queue_t *q, void *item, uint32_t timeout_ms);
/* Copy the oldest item without removing it. */
bool os_queue_peek(os_queue_t *q, void *item);

/* mutex with priority inheritance where the port supports it */
os_mutex_t *os_mutex_create(void);
bool os_mutex_lock(os_mutex_t *m, uint32_t timeout_ms);
void os_mutex_unlock(os_mutex_t *m);

/* event bits, used for the liveness flags of the tasks */
os_events_t *os_events_create(void);
void     os_events_set(os_events_t *e, uint32_t bits);
uint32_t os_events_take(os_events_t *e);   /* returns the bits set so far and clears them */

/* tasks: a higher number is a higher priority (as in FreeRTOS) */
os_task_t *os_task_create(const char *name, os_task_fn fn, void *arg, int priority, size_t stack_bytes);
/* direct-to-task notification: safe to call from an interrupt handler on the board */
void os_task_notify(os_task_t *t);
/* wait in the calling task for a notification; true if one arrived */
bool os_task_notify_wait(uint32_t timeout_ms);

uint32_t os_atomic_inc(volatile uint32_t *v);   /* returns the new value */

#ifdef __cplusplus
}
#endif
#endif
