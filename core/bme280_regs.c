#include "bme280_regs.h"

void bme280_split_burst(const uint8_t b[BME280_DATA_LEN],
                        int32_t *adc_p, int32_t *adc_t, int32_t *adc_h) {
    *adc_p = (int32_t)(((uint32_t)b[0] << 12) | ((uint32_t)b[1] << 4) | (b[2] >> 4));
    *adc_t = (int32_t)(((uint32_t)b[3] << 12) | ((uint32_t)b[4] << 4) | (b[5] >> 4));
    *adc_h = (int32_t)(((uint32_t)b[6] << 8) | b[7]);
}

bme280_status_t bme280_sample_from_burst(const bme280_calib_t *c,
                                         const uint8_t b[BME280_DATA_LEN],
                                         env_sample_t *out) {
    int32_t adc_p, adc_t, adc_h, t_fine;
    bme280_split_burst(b, &adc_p, &adc_t, &adc_h);
    if (adc_p == BME280_SKIPPED || adc_t == BME280_SKIPPED) return BME280_ERR_SKIPPED;

    out->temp_c100 = bme280_comp_temp(c, adc_t, &t_fine);
    uint32_t p_q24_8 = bme280_comp_press(c, adc_p, t_fine);
    out->press_pa = (p_q24_8 + 128) >> 8;
    uint32_t h_q22_10 = bme280_comp_hum(c, adc_h, t_fine);
    out->hum_pct100 = (uint32_t)(((uint64_t)h_q22_10 * 100 + 512) >> 10);
    return BME280_OK;
}
