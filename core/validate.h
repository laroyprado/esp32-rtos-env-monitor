#ifndef VALIDATE_H
#define VALIDATE_H
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VALID_OK = 0,
    VALID_OUT_OF_RANGE,   /* outside what the sensor or physics allows */
    VALID_JUMP            /* changed too much since the last good sample */
} valid_result_t;

/* Limits are fixed point, same units as env_sample_t. */
typedef struct {
    int32_t  temp_min_c100, temp_max_c100;
    uint32_t hum_max_pct100;
    uint32_t press_min_pa, press_max_pa;
    int32_t  max_jump_temp_c100;
    int32_t  max_jump_hum_pct100;
    int32_t  max_jump_press_pa;
} valid_limits_t;

typedef struct {
    valid_limits_t lim;
    env_sample_t   last;
    int            have_last;
} validator_t;

/* Defaults: the BME280 operating range, and jumps no real room can produce in one second. */
valid_limits_t valid_default_limits(void);

void validator_init(validator_t *v, const valid_limits_t *lim);
/* A rejected sample does not update the reference. */
valid_result_t validator_check(validator_t *v, const env_sample_t *s);

#ifdef __cplusplus
}
#endif

#endif
