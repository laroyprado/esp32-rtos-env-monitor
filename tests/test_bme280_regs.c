#include <string.h>
#include "minitest.h"
#include "bme280_regs.h"

static void example_calib(bme280_calib_t *c) {
    memset(c, 0, sizeof *c);
    c->T1 = 27504; c->T2 = 26435; c->T3 = -1000;
    c->P1 = 36477; c->P2 = -10685; c->P3 = 3024; c->P4 = 2855; c->P5 = 140;
    c->P6 = -7; c->P7 = 15500; c->P8 = -14600; c->P9 = 6000;
    c->H1 = 75; c->H2 = 362; c->H3 = 0; c->H4 = 317; c->H5 = 50; c->H6 = 30;
}

static void test_split_burst(void) {
    /* press 415148 = 0x655AC, temp 519888 = 0x7EED0, hum 0x7530 = 30000 */
    uint8_t b[8] = {0x65, 0x5A, 0xC0, 0x7E, 0xED, 0x00, 0x75, 0x30};
    int32_t p, t, h;
    bme280_split_burst(b, &p, &t, &h);
    CHECK_EQ(p, 415148); CHECK_EQ(t, 519888); CHECK_EQ(h, 30000);
}

static void test_sample_from_burst(void) {
    bme280_calib_t c; env_sample_t s;
    uint8_t b[8] = {0x65, 0x5A, 0xC0, 0x7E, 0xED, 0x00, 0x75, 0x30};
    example_calib(&c);
    CHECK_EQ(bme280_sample_from_burst(&c, b, &s), BME280_OK);
    CHECK_EQ(s.temp_c100, 2508);
    CHECK_EQ(s.press_pa, 100653);
    CHECK(s.hum_pct100 <= 10000);
}

static void test_skipped_measurement(void) {
    bme280_calib_t c; env_sample_t s;
    uint8_t b[8] = {0x80, 0x00, 0x00, 0x7E, 0xED, 0x00, 0x75, 0x30};  /* pressure skipped */
    example_calib(&c);
    CHECK_EQ(bme280_sample_from_burst(&c, b, &s), BME280_ERR_SKIPPED);
}

int main(void) {
    RUN(test_split_burst);
    RUN(test_sample_from_burst);
    RUN(test_skipped_measurement);
    return TEST_REPORT();
}
