/* Everything the application needs from the hardware. The ESP32 port implements it with
   the I2C, GPIO, UART and TWAI drivers; the host port implements it with a fake sensor. */
#ifndef HAL_H
#define HAL_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* I2C: return 0 on success, negative on NACK or timeout. Callers hold the bus mutex. */
int hal_i2c_read(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len);
int hal_i2c_write(uint8_t addr, uint8_t reg, uint8_t value);

void hal_led_set(int on);
void hal_buzzer_set(int on);

/* Three short lines of text on the OLED (talks I2C: the caller holds the bus mutex). */
void hal_display_draw(const char *line1, const char *line2, const char *line3);

/* One line of text on the UART (host: stdout). */
void hal_log_line(const char *line);

/* Send a CAN frame. t_ms is the time since start, used by the host port for the log. */
void hal_can_send(uint32_t id, const uint8_t *data, uint8_t len, uint32_t t_ms);

/* Called once per loop of every task. The host simulation uses it to freeze a task on
   purpose; on the board it does nothing. */
void hal_fault_point(const char *task_name);

/* The watchdog: the supervisor feeds it while all tasks are alive and stops feeding it
   when one is stuck, which makes the board reset. The host port records the request. */
void hal_wdt_feed(void);
void hal_wdt_expect_reset(const char *reason);

#ifdef __cplusplus
}
#endif
#endif
