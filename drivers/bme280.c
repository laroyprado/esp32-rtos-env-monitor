#include "bme280.h"
#include "hal.h"

int bme280_dev_init(bme280_dev_t *dev, uint8_t addr) {
    uint8_t id, a[BME280_CALIB_A_LEN], b[BME280_CALIB_B_LEN];
    dev->addr = addr;

    if (hal_i2c_read(addr, BME280_REG_ID, &id, 1) != 0) return BME_ERR_I2C;
    if (id != BME280_CHIP_ID) return BME_ERR_ID;

    if (hal_i2c_read(addr, BME280_REG_CALIB_A, a, sizeof a) != 0) return BME_ERR_I2C;
    if (hal_i2c_read(addr, BME280_REG_CALIB_B, b, sizeof b) != 0) return BME_ERR_I2C;
    bme280_calib_parse(a, b, &dev->calib);

    /* humidity oversampling x1 must be written before ctrl_meas; then T x1, P x1, normal mode */
    if (hal_i2c_write(addr, BME280_REG_CTRL_HUM, 0x01) != 0) return BME_ERR_I2C;
    if (hal_i2c_write(addr, BME280_REG_CTRL_MEAS, 0x27) != 0) return BME_ERR_I2C;
    return BME_OK;
}

int bme280_dev_read_burst(const bme280_dev_t *dev, uint8_t burst[BME280_DATA_LEN], int attempts) {
    for (int i = 0; i < attempts; i++) {
        if (hal_i2c_read(dev->addr, BME280_REG_DATA, burst, BME280_DATA_LEN) == 0) return BME_OK;
    }
    return BME_ERR_I2C;
}
