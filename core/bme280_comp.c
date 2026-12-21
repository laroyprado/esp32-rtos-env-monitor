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
