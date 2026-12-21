#include <string.h>
#include "minitest.h"
#include "bme280_comp.h"

/* Calibration and raw values of the worked example in the Bosch reference driver (as I have them; see the pressure test for the tolerance). */
static void example_calib(bme280_calib_t *c) {
    memset(c, 0, sizeof *c);
    c->T1 = 27504; c->T2 = 26435; c->T3 = -1000;
}

static void test_reference_temperature(void) {
    bme280_calib_t c; int32_t tf;
    example_calib(&c);
    int32_t t = bme280_comp_temp(&c, 519888, &tf);
    CHECK_EQ(t, 2508);        /* 25.08 degC */
    CHECK_EQ(tf, 128422);
}

static void test_temperature_is_monotonic(void) {
    bme280_calib_t c; int32_t tf, prev = -100000;
    example_calib(&c);
    for (int32_t adc = 400000; adc < 600000; adc += 1000) {
        int32_t t = bme280_comp_temp(&c, adc, &tf);
        CHECK(t >= prev);
        prev = t;
    }
}

static void test_calibration_parse(void) {
    uint8_t a[BME280_CALIB_A_LEN] = {0}, b[BME280_CALIB_B_LEN] = {0};
    bme280_calib_t c;
    a[0] = 0x70; a[1] = 0x6B;            /* T1 = 27504 */
    a[2] = 0x43; a[3] = 0x67;            /* T2 = 26435 */
    a[4] = 0x18; a[5] = 0xFC;            /* T3 = -1000 */
    a[25] = 75;                          /* H1 */
    b[0] = 0x6A; b[1] = 0x01;            /* H2 = 362 */
    b[3] = 0x14; b[4] = 0x2B; b[5] = 0x03; b[6] = 0x1E; /* H4 = 0x14<<4|0xB, H5 = 3<<4|2 */
    bme280_calib_parse(a, b, &c);
    CHECK_EQ(c.T1, 27504); CHECK_EQ(c.T2, 26435); CHECK_EQ(c.T3, -1000);
    CHECK_EQ(c.H1, 75); CHECK_EQ(c.H2, 362);
    CHECK_EQ(c.H4, (0x14 << 4) | 0xB);
    CHECK_EQ(c.H5, (3 << 4) | 2);
    CHECK_EQ(c.H6, 30);
}

int main(void) {
    RUN(test_reference_temperature);
    RUN(test_temperature_is_monotonic);
    RUN(test_calibration_parse);
    return TEST_REPORT();
}
