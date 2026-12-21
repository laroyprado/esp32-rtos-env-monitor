#include <math.h>
#include <string.h>
#include "minitest.h"
#include "bme280_comp.h"

static void example_calib(bme280_calib_t *c) {
    memset(c, 0, sizeof *c);
    c->T1 = 27504; c->T2 = 26435; c->T3 = -1000;
    c->P1 = 36477; c->P2 = -10685; c->P3 = 3024; c->P4 = 2855; c->P5 = 140;
    c->P6 = -7; c->P7 = 15500; c->P8 = -14600; c->P9 = 6000;
    c->H1 = 75; c->H2 = 362; c->H3 = 0; c->H4 = 317; c->H5 = 50; c->H6 = 30;
}

/* Floating point versions from the datasheet appendix, used as a cross-check. */
static double ref_tfine(const bme280_calib_t *c, double adc_t) {
    double v1 = (adc_t / 16384.0 - c->T1 / 1024.0) * c->T2;
    double d = adc_t / 131072.0 - c->T1 / 8192.0;
    return v1 + d * d * c->T3;
}

static double ref_press(const bme280_calib_t *c, double adc_p, double tf) {
    double v1 = tf / 2.0 - 64000.0;
    double v2 = v1 * v1 * c->P6 / 32768.0;
    v2 = v2 + v1 * c->P5 * 2.0;
    v2 = v2 / 4.0 + c->P4 * 65536.0;
    v1 = (c->P3 * v1 * v1 / 524288.0 + c->P2 * v1) / 524288.0;
    v1 = (1.0 + v1 / 32768.0) * c->P1;
    double p = 1048576.0 - adc_p;
    p = (p - v2 / 4096.0) * 6250.0 / v1;
    v1 = c->P9 * p * p / 2147483648.0;
    v2 = p * c->P8 / 32768.0;
    return p + (v1 + v2 + c->P7) / 16.0;
}

static double ref_hum(const bme280_calib_t *c, double adc_h, double tf) {
    double v = tf - 76800.0;
    v = (adc_h - (c->H4 * 64.0 + c->H5 / 16384.0 * v)) *
        (c->H2 / 65536.0 * (1.0 + c->H6 / 67108864.0 * v * (1.0 + c->H3 / 67108864.0 * v)));
    v = v * (1.0 - c->H1 * v / 524288.0);
    return v < 0 ? 0 : (v > 100 ? 100 : v);
}

static void test_reference_pressure(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    bme280_comp_temp(&c, 519888, &tf);
    uint32_t p = bme280_comp_press(&c, 415148, tf);
    /* The reference example gives 100653.27 Pa; allow 0.1 Pa for the rounding of the example values. */
    CHECK_NEAR(p / 256.0, 100653.27, 0.1);
}

static void test_pressure_matches_float_reference(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    for (int32_t adc_t = 480000; adc_t <= 560000; adc_t += 20000) {
        bme280_comp_temp(&c, adc_t, &tf);
        for (int32_t adc_p = 380000; adc_p <= 450000; adc_p += 10000) {
            double got = bme280_comp_press(&c, adc_p, tf) / 256.0;
            CHECK_NEAR(got, ref_press(&c, adc_p, tf), 1.0);   /* within 1 Pa */
        }
    }
}

static void test_humidity_matches_float_reference(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    bme280_comp_temp(&c, 519888, &tf);
    for (int32_t adc_h = 20000; adc_h <= 40000; adc_h += 2000) {
        double got = bme280_comp_hum(&c, adc_h, tf) / 1024.0;
        CHECK_NEAR(got, ref_hum(&c, adc_h, tf), 0.1);          /* within 0.1 %RH */
    }
}

static void test_humidity_is_clamped(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    bme280_comp_temp(&c, 519888, &tf);
    CHECK_EQ(bme280_comp_hum(&c, 0, tf), 0);
    CHECK(bme280_comp_hum(&c, 65535, tf) <= 100 * 1024);
}

static void test_zero_p1_is_rejected(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    c.P1 = 0;
    bme280_comp_temp(&c, 519888, &tf);
    CHECK_EQ(bme280_comp_press(&c, 415148, tf), 0);
}

int main(void) {
    RUN(test_reference_pressure);
    RUN(test_pressure_matches_float_reference);
    RUN(test_humidity_matches_float_reference);
    RUN(test_humidity_is_clamped);
    RUN(test_zero_p1_is_rejected);
    return TEST_REPORT();
}
