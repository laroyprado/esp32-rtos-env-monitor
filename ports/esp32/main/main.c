#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "esp_task_wdt.h"
#include "app.h"
#include "pins.h"

void hal_init(void);

static app_t s_app;

static const char *reset_reason_text(esp_reset_reason_t r) {
    switch (r) {
    case ESP_RST_POWERON:  return "power_on";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_TASK_WDT: return "task_watchdog";
    case ESP_RST_INT_WDT:  return "interrupt_watchdog";
    case ESP_RST_PANIC:    return "panic";
    case ESP_RST_SW:       return "software";
    default:               return "other";
    }
}

/* The button interrupt only debounces and notifies the alarm task. */
static void IRAM_ATTR button_isr(void *arg) {
    static int64_t last;
    int64_t now = esp_timer_get_time();
    if (now - last < BUTTON_DEBOUNCE_US) return;
    last = now;
    app_button_pressed((app_t *)arg);
}

void app_main(void) {
    hal_init();
    app_init(&s_app);
    app_log_event(&s_app, "boot", reset_reason_text(esp_reset_reason()));

    gpio_config_t btn = { .pin_bit_mask = 1ULL << PIN_BUTTON, .mode = GPIO_MODE_INPUT,
                          .pull_up_en = GPIO_PULLUP_ENABLE, .intr_type = GPIO_INTR_NEGEDGE };
    gpio_config(&btn);

    app_start(&s_app);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_BUTTON, button_isr, &s_app);
}
