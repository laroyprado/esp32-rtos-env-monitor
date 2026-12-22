/* Control surface of the host simulation: the fake sensor, scenarios and recorded outputs. */
#ifndef HOST_SIM_H
#define HOST_SIM_H
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- fake BME280 on the fake I2C bus (address 0x76; the display answers at 0x3C) ---- */
void fake_bme280_set(int32_t temp_c100, uint32_t hum_pct100, uint32_t press_pa);
void fake_bme280_set_nack(int on);       /* the wire came loose */
void fake_bme280_set_chip_id(uint8_t id);

/* ---- recorded outputs ---- */
void host_set_log_file(FILE *f);         /* where hal_log_line writes (default stdout) */
void host_set_candump(FILE *f, const char *iface, uint64_t epoch_s);
int  host_led(void);
int  host_buzzer(void);
uint32_t host_display_draws(void);
int  host_reset_requested(void);         /* the supervisor stopped feeding the watchdog */
const char *host_reset_reason(void);
uint32_t host_wdt_feeds(void);

/* ---- fault injection ---- */
void host_freeze_task(const char *name, int on);   /* the task blocks at its next fault point */
void host_hold_display(int on);                    /* the display keeps the I2C bus busy */

/* ---- scenarios ---- */
typedef struct scenario scenario_t;
scenario_t *scenario_load(const char *path);       /* NULL if the file cannot be read */
uint32_t scenario_duration_ms(const scenario_t *s);
/* Apply everything due at `now_ms`; `on_button` is called for each button event. */
void scenario_update(scenario_t *s, uint32_t now_ms, void (*on_button)(void));

#ifdef __cplusplus
}
#endif
#endif
