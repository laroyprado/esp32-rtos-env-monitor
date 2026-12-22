#include "minitest.h"
#include "bme280.h"
#include "host_sim.h"

static void read_sample(bme280_dev_t *dev, env_sample_t *s) {
    uint8_t b[BME280_DATA_LEN];
    CHECK_EQ(bme280_dev_read_burst(dev, b, 3), BME_OK);
    CHECK_EQ(bme280_sample_from_burst(&dev->calib, b, s), BME280_OK);
}

static void test_driver_reads_what_the_fake_sensor_holds(void) {
    bme280_dev_t dev; env_sample_t s;
    fake_bme280_set_nack(0); fake_bme280_set_chip_id(0x60);
    CHECK_EQ(bme280_dev_init(&dev, 0x76), BME_OK);
    fake_bme280_set(2463, 5120, 101340);
    read_sample(&dev, &s);
    CHECK_NEAR(s.temp_c100, 2463, 5);
    CHECK_NEAR(s.hum_pct100, 5120, 50);
    CHECK_NEAR(s.press_pa, 101340, 5);
}

static void test_a_range_of_conditions(void) {
    bme280_dev_t dev; env_sample_t s;
    bme280_dev_init(&dev, 0x76);
    for (int t = -1000; t <= 4500; t += 1100) {
        for (int p = 95000; p <= 105000; p += 5000) {
            fake_bme280_set(t, 6000, (uint32_t)p);
            read_sample(&dev, &s);
            CHECK_NEAR(s.temp_c100, t, 5);
            CHECK_NEAR(s.press_pa, p, 5);
        }
    }
}

static void test_wrong_chip_id_is_refused(void) {
    bme280_dev_t dev;
    fake_bme280_set_chip_id(0x58);       /* a BMP280 */
    CHECK_EQ(bme280_dev_init(&dev, 0x76), BME_ERR_ID);
    fake_bme280_set_chip_id(0x60);
}

static void test_loose_wire(void) {
    bme280_dev_t dev; uint8_t b[BME280_DATA_LEN];
    bme280_dev_init(&dev, 0x76);
    fake_bme280_set_nack(1);
    CHECK_EQ(bme280_dev_read_burst(&dev, b, 3), BME_ERR_I2C);
    CHECK_EQ(bme280_dev_init(&dev, 0x76), BME_ERR_I2C);
    fake_bme280_set_nack(0);
    CHECK_EQ(bme280_dev_read_burst(&dev, b, 3), BME_OK);
}

int main(void) {
    RUN(test_driver_reads_what_the_fake_sensor_holds);
    RUN(test_a_range_of_conditions);
    RUN(test_wrong_chip_id_is_refused);
    RUN(test_loose_wire);
    return TEST_REPORT();
}
