#ifndef ALARM_SM_H
#define ALARM_SM_H
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { ALARM_NORMAL = 0, ALARM_WARN, ALARM_ALARM } alarm_state_t;
typedef enum { LED_OFF = 0, LED_ON, LED_SLOW, LED_FAST } led_pattern_t;

/* Thresholds in the unit of the quantity (temp_c100 or hum_pct100). */
typedef struct { int32_t warn, alarm, hyst; } threshold_t;

typedef struct {
    threshold_t temp;  /* 0.01 degC */
    threshold_t hum;   /* 0.01 %    */
} alarm_config_t;

typedef struct {
    alarm_state_t state;
    led_pattern_t led;
    int buzzer;
} alarm_output_t;

typedef struct {
    alarm_config_t cfg;
    alarm_state_t temp_level, hum_level;
    alarm_state_t state;
} alarm_sm_t;

/* 30/35 C, 75/85 %, hysteresis 1 C and 3 %. Values are examples; the logic is the point. */
alarm_config_t alarm_default_config(void);

void alarm_sm_init(alarm_sm_t *sm, const alarm_config_t *cfg);
alarm_state_t alarm_sm_on_sample(alarm_sm_t *sm, const env_sample_t *s);
alarm_output_t alarm_sm_output(const alarm_sm_t *sm);

#ifdef __cplusplus
}
#endif

#endif
