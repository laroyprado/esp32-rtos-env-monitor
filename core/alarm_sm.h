#ifndef ALARM_SM_H
#define ALARM_SM_H
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ALARM_NORMAL = 0,
    ALARM_WARN,
    ALARM_ALARM,
    ALARM_SILENCED,      /* alarm acknowledged with the button: buzzer off, LED stays */
    ALARM_SENSOR_FAIL    /* never silent: its own LED pattern */
} alarm_state_t;

typedef enum { LED_OFF = 0, LED_ON, LED_SLOW, LED_FAST, LED_FAIL } led_pattern_t;

/* Thresholds in the unit of the quantity (temp_c100 or hum_pct100). */
typedef struct { int32_t warn, alarm, hyst; } threshold_t;

typedef struct {
    threshold_t temp;            /* 0.01 degC */
    threshold_t hum;             /* 0.01 %    */
    int32_t silence_rearm_temp;  /* temperature rise that cancels a silence, 0.01 degC */
    int fail_after_invalid;      /* consecutive invalid readings that mean a sensor failure */
    int recover_after_valid;     /* consecutive valid readings needed to leave the failure */
} alarm_config_t;

typedef struct {
    alarm_state_t state;
    led_pattern_t led;
    int buzzer;
} alarm_output_t;

typedef struct {
    alarm_config_t cfg;
    alarm_state_t temp_level, hum_level;   /* NORMAL, WARN or ALARM only */
    alarm_state_t state;
    int invalid_run, valid_run;
    int32_t silenced_at_temp;
    int32_t last_temp_c100;
} alarm_sm_t;

/* 30/35 C, 75/85 %, hysteresis 1 C and 3 %, silence cancelled by +2 C, 3 and 3 readings. */
alarm_config_t alarm_default_config(void);

void alarm_sm_init(alarm_sm_t *sm, const alarm_config_t *cfg);

/* `valid` is 0 when the reading was rejected or the sensor did not answer. */
alarm_state_t alarm_sm_on_sample(alarm_sm_t *sm, const env_sample_t *s, int valid);
void alarm_sm_on_button(alarm_sm_t *sm);
alarm_output_t alarm_sm_output(const alarm_sm_t *sm);

const char *alarm_state_name(alarm_state_t s);

#ifdef __cplusplus
}
#endif

#endif
