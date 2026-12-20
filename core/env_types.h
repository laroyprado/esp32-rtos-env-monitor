#ifndef ENV_TYPES_H
#define ENV_TYPES_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One compensated reading. Fixed point on purpose: no floats in the core. */
typedef struct {
    int32_t  temp_c100;   /* temperature, 0.01 degC      (2463 = 24.63 C)  */
    uint32_t hum_pct100;  /* relative humidity, 0.01 %   (5120 = 51.20 %)  */
    uint32_t press_pa;    /* pressure, Pa                (101340 = 1013.4 hPa) */
} env_sample_t;

#ifdef __cplusplus
}
#endif

#endif
