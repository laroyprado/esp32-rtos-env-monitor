#ifndef BME280_REGS_H
#define BME280_REGS_H
#include <stdint.h>
#include "bme280_comp.h"
#include "env_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define BME280_ADDR_SDO_GND   0x76
#define BME280_ADDR_SDO_VDDIO 0x77

#define BME280_REG_CALIB_A    0x88
#define BME280_REG_ID         0xD0
#define BME280_REG_RESET      0xE0
#define BME280_REG_CALIB_B    0xE1
#define BME280_REG_CTRL_HUM   0xF2
#define BME280_REG_STATUS     0xF3
#define BME280_REG_CTRL_MEAS  0xF4
#define BME280_REG_CONFIG     0xF5
#define BME280_REG_DATA       0xF7   /* 8 bytes: press[3] temp[3] hum[2] */
#define BME280_DATA_LEN       8

#define BME280_CHIP_ID        0x60
#define BME280_SKIPPED        0x80000 /* value of a disabled measurement */

typedef enum { BME280_OK = 0, BME280_ERR_SKIPPED = -1 } bme280_status_t;

/* Split the 8-byte burst into the three raw ADC words. */
void bme280_split_burst(const uint8_t b[BME280_DATA_LEN],
                        int32_t *adc_p, int32_t *adc_t, int32_t *adc_h);

/* Burst -> compensated sample in the fixed point units of env_sample_t. */
bme280_status_t bme280_sample_from_burst(const bme280_calib_t *c,
                                         const uint8_t b[BME280_DATA_LEN],
                                         env_sample_t *out);

#ifdef __cplusplus
}
#endif

#endif
