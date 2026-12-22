#ifndef BME280_COMP_H
#define BME280_COMP_H
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Calibration words stored in the sensor (datasheet section 4.2.2). */
typedef struct {
    uint16_t T1; int16_t T2, T3;
    uint16_t P1; int16_t P2, P3, P4, P5, P6, P7, P8, P9;
    uint8_t  H1; int16_t H2; uint8_t H3; int16_t H4, H5; int8_t H6;
} bme280_calib_t;

#define BME280_CALIB_A_LEN 26  /* registers 0x88..0xA1 */
#define BME280_CALIB_B_LEN 7   /* registers 0xE1..0xE7 */

/* Build the calibration struct from the two raw register blocks. */
void bme280_calib_parse(const uint8_t a[BME280_CALIB_A_LEN],
                        const uint8_t b[BME280_CALIB_B_LEN],
                        bme280_calib_t *out);

/* Temperature in 0.01 degC. Also returns t_fine, needed by pressure and humidity. */
int32_t bme280_comp_temp(const bme280_calib_t *c, int32_t adc_t, int32_t *t_fine);

/* Pressure in Pa, Q24.8 fixed point (divide by 256). Returns 0 if the calibration is invalid. */
uint32_t bme280_comp_press(const bme280_calib_t *c, int32_t adc_p, int32_t t_fine);

/* Relative humidity in %RH, Q22.10 fixed point (divide by 1024). */
uint32_t bme280_comp_hum(const bme280_calib_t *c, int32_t adc_h, int32_t t_fine);

#ifdef __cplusplus
}
#endif

#endif
