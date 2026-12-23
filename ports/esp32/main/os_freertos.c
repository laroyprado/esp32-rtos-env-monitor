/* os.h on top of FreeRTOS (ESP-IDF). Not compiled in CI: needs the ESP-IDF toolchain. */
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "os.h"

struct os_queue { QueueHandle_t h; size_t item_size; };

static TickType_t ticks(uint32_t ms) {
    return ms == OS_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(ms);
}

uint32_t os_now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
void os_delay_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

os_queue_t *os_queue_create(size_t item_size, size_t length) {
    os_queue_t *q = malloc(sizeof *q);
    if (!q) abort();
    q->item_size = item_size;
    q->h = xQueueCreate((UBaseType_t)length, (UBaseType_t)item_size);
    if (!q->h) abort();
    return q;
}

bool os_queue_send(os_queue_t *q, const void *item, uint32_t timeout_ms) {
    return xQueueSend(q->h, item, ticks(timeout_ms)) == pdTRUE;
}

bool os_queue_send_drop_oldest(os_queue_t *q, const void *item) {
    bool dropped = false;
    if (xQueueSend(q->h, item, 0) != pdTRUE) {
        uint8_t discard[128];
        if (q->item_size <= sizeof discard) xQueueReceive(q->h, discard, 0);
        dropped = true;
        xQueueSend(q->h, item, 0);
    }
    return dropped;
}

void os_queue_overwrite(os_queue_t *q, const void *item) { xQueueOverwrite(q->h, item); }
bool os_queue_recv(os_queue_t *q, void *item, uint32_t timeout_ms) { return xQueueReceive(q->h, item, ticks(timeout_ms)) == pdTRUE; }
bool os_queue_peek(os_queue_t *q, void *item) { return xQueuePeek(q->h, item, 0) == pdTRUE; }

/* xSemaphoreCreateMutex gives priority inheritance. */
os_mutex_t *os_mutex_create(void) { return (os_mutex_t *)xSemaphoreCreateMutex(); }
bool os_mutex_lock(os_mutex_t *m, uint32_t timeout_ms) { return xSemaphoreTake((SemaphoreHandle_t)m, ticks(timeout_ms)) == pdTRUE; }
void os_mutex_unlock(os_mutex_t *m) { xSemaphoreGive((SemaphoreHandle_t)m); }

os_events_t *os_events_create(void) { return (os_events_t *)xEventGroupCreate(); }
void os_events_set(os_events_t *e, uint32_t bits) { xEventGroupSetBits((EventGroupHandle_t)e, bits); }
uint32_t os_events_take(os_events_t *e) { return (uint32_t)xEventGroupClearBits((EventGroupHandle_t)e, 0xFFFFFF); }

os_task_t *os_task_create(const char *name, os_task_fn fn, void *arg, int priority, size_t stack_bytes) {
    TaskHandle_t h = NULL;
    if (xTaskCreate(fn, name, (uint32_t)stack_bytes, arg, (UBaseType_t)priority, &h) != pdPASS) abort();
    return (os_task_t *)h;
}

void os_task_notify(os_task_t *t) {
    if (xPortInIsrContext()) {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR((TaskHandle_t)t, &woken);
        if (woken) portYIELD_FROM_ISR();
    } else {
        xTaskNotifyGive((TaskHandle_t)t);
    }
}

bool os_task_notify_wait(uint32_t timeout_ms) { return ulTaskNotifyTake(pdTRUE, ticks(timeout_ms)) > 0; }

uint32_t os_atomic_inc(volatile uint32_t *v) { return __atomic_add_fetch(v, 1, __ATOMIC_SEQ_CST); }
