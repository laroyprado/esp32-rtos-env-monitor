/* hal.h on the ESP32: I2C, GPIO, UART console, TWAI (CAN), the OLED and the task watchdog.
   Written for ESP-IDF 5.4. Compiles; not run on a board yet. */
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/twai.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "hal.h"
#include "pins.h"
#include "ssd1306.h"

static const char *TAG = "hal";
static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev[2];     /* 0x76 and 0x3C */
static const uint8_t s_addr[2] = { 0x76, 0x3C };
static int s_can_ready;

static i2c_master_dev_handle_t dev_for(uint8_t addr) {
    for (int i = 0; i < 2; i++) if (s_addr[i] == addr) return s_dev[i];
    return NULL;
}

void hal_init(void) {
    gpio_config_t out = { .pin_bit_mask = (1ULL << PIN_LED) | (1ULL << PIN_BUZZER), .mode = GPIO_MODE_OUTPUT };
    gpio_config(&out);

    i2c_master_bus_config_t bus = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_I2C_SDA, .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus, &s_bus));
    for (int i = 0; i < 2; i++) {
        i2c_device_config_t d = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = s_addr[i], .scl_speed_hz = I2C_SPEED_HZ };
        ESP_ERROR_CHECK(i2c_master_bus_add_device(s_bus, &d, &s_dev[i]));
    }

    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g, &t, &f) == ESP_OK && twai_start() == ESP_OK) s_can_ready = 1;
    else ESP_LOGW(TAG, "CAN not started (no transceiver?); frames will be skipped");
}

int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len) {
    i2c_master_dev_handle_t d = dev_for(addr);
    if (!d) return -1;
    return i2c_master_transmit_receive(d, &reg, 1, buf, len, 50) == ESP_OK ? 0 : -1;
}

int hal_i2c_write(uint8_t addr, uint8_t reg, uint8_t value) {
    i2c_master_dev_handle_t d = dev_for(addr);
    if (!d) return -1;
    uint8_t b[2] = { reg, value };
    return i2c_master_transmit(d, b, 2, 50) == ESP_OK ? 0 : -1;
}

void hal_led_set(int on) { gpio_set_level(PIN_LED, on); }
void hal_buzzer_set(int on) { gpio_set_level(PIN_BUZZER, on); }

static int oled_write(void *ctx, uint8_t control, const uint8_t *data, size_t len) {
    (void)ctx;
    uint8_t buf[SSD1306_W + 1];                  /* control byte + one page */
    for (size_t off = 0; off < len; off += SSD1306_W) {
        size_t n = len - off < SSD1306_W ? len - off : SSD1306_W;
        buf[0] = control;
        memcpy(buf + 1, data + off, n);
        if (i2c_master_transmit(s_dev[1], buf, n + 1, 50) != ESP_OK) return -1;
    }
    return 0;
}

void hal_display_draw(const char *l1, const char *l2, const char *l3) {
    static ssd1306_t oled;
    static int ready;
    if (!ready) {                                 /* no screen yet, or it was unplugged: try again */
        if (ssd1306_init(&oled, oled_write, NULL) != 0) return;
        ready = 1;
    }
    ssd1306_clear(&oled);
    ssd1306_text(&oled, 0, 1, l1);
    ssd1306_text(&oled, 0, 3, l2);
    ssd1306_text(&oled, 0, 5, l3);
    if (ssd1306_flush(&oled) != 0) ready = 0;     /* the next call initialises it again */
}

void hal_log_line(const char *line) { printf("%s\n", line); }

void hal_can_send(uint32_t id, const uint8_t *data, uint8_t len, uint32_t t_ms) {
    (void)t_ms;
    if (!s_can_ready) return;
    twai_message_t m = { .identifier = id, .data_length_code = len };
    memcpy(m.data, data, len);
    twai_transmit(&m, 0);                    /* never block the alarm task on the bus */
}

void hal_fault_point(const char *task_name) { (void)task_name; }

void hal_wdt_feed(void) {
    static int added;
    if (!added) { esp_task_wdt_add(NULL); added = 1; }   /* the supervisor subscribes itself */
    esp_task_wdt_reset();
}

void hal_wdt_expect_reset(const char *reason) { ESP_LOGE(TAG, "watchdog will reset the chip: %s", reason); }
