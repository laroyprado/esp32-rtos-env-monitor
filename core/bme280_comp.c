#include "bme280_comp.h"

static uint16_t u16le(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static int16_t  s16le(const uint8_t *p) { return (int16_t)u16le(p); }

void bme280_calib_parse(const uint8_t a[BME280_CALIB_A_LEN],
                        const uint8_t b[BME280_CALIB_B_LEN],
                        bme280_calib_t *c) {
    c->T1 = u16le(a + 0);  c->T2 = s16le(a + 2);  c->T3 = s16le(a + 4);
    c->P1 = u16le(a + 6);  c->P2 = s16le(a + 8);  c->P3 = s16le(a + 10);
    c->P4 = s16le(a + 12); c->P5 = s16le(a + 14); c->P6 = s16le(a + 16);
    c->P7 = s16le(a + 18); c->P8 = s16le(a + 20); c->P9 = s16le(a + 22);
    c->H1 = a[25];                       /* 0xA1 */
    c->H2 = s16le(b + 0);                /* 0xE1, 0xE2 */
    c->H3 = b[2];                        /* 0xE3 */
    /* H4 = 0xE4[7:0] << 4 | 0xE5[3:0], H5 = 0xE6[7:0] << 4 | 0xE5[7:4]; E4 and E6 are signed */
    c->H4 = (int16_t)(((int8_t)b[3] * 16) | (b[4] & 0x0F));
    c->H5 = (int16_t)(((int8_t)b[5] * 16) | (b[4] >> 4));
    c->H6 = (int8_t)b[6];                /* 0xE7 */
}

int32_t bme280_comp_temp(const bme280_calib_t *c, int32_t adc_t, int32_t *t_fine) {
    int32_t var1 = (((adc_t >> 3) - ((int32_t)c->T1 << 1)) * (int32_t)c->T2) >> 11;
    int32_t d = (adc_t >> 4) - (int32_t)c->T1;
    int32_t var2 = (((d * d) >> 12) * (int32_t)c->T3) >> 14;
    *t_fine = var1 + var2;
    return (*t_fine * 5 + 128) >> 8;
}

uint32_t bme280_comp_press(const bme280_calib_t *c, int32_t adc_p, int32_t t_fine) {
    int64_t var1 = (int64_t)t_fine - 128000;
    int64_t var2 = var1 * var1 * (int64_t)c->P6;
    var2 = var2 + ((var1 * (int64_t)c->P5) << 17);
    var2 = var2 + ((int64_t)c->P4 << 35);
    var1 = ((var1 * var1 * (int64_t)c->P3) >> 8) + ((var1 * (int64_t)c->P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1) * (int64_t)c->P1) >> 33;
    if (var1 == 0) return 0;  /* avoid a division by zero */
    int64_t p = 1048576 - adc_p;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = ((int64_t)c->P9 * (p >> 13) * (p >> 13)) >> 25;
    var2 = ((int64_t)c->P8 * p) >> 19;
    p = ((p + var1 + var2) >> 8) + ((int64_t)c->P7 << 4);
    return (uint32_t)p;
}

uint32_t bme280_comp_hum(const bme280_calib_t *c, int32_t adc_h, int32_t t_fine) {
    int32_t v = t_fine - 76800;
    v = (((((adc_h << 14) - ((int32_t)c->H4 << 20) - ((int32_t)c->H5 * v)) + 16384) >> 15) *
         (((((((v * (int32_t)c->H6) >> 10) * (((v * (int32_t)c->H3) >> 11) + 32768)) >> 10) + 2097152) *
           (int32_t)c->H2 + 8192) >> 14));
    v = v - (((((v >> 15) * (v >> 15)) >> 7) * (int32_t)c->H1) >> 4);
    v = v < 0 ? 0 : v;
    v = v > 419430400 ? 419430400 : v;
    return (uint32_t)(v >> 12);
}
