#ifndef BME280_DRIVER_H
#define BME280_DRIVER_H
#include <stdint.h>
#include "bme280_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BME_OK = 0,
    BME_ERR_I2C = -1,     /* NACK or timeout */
    BME_ERR_ID = -2,      /* register 0xD0 is not 0x60: wrong or counterfeit chip */
} bme_err_t;

typedef struct {
    uint8_t addr;
    bme280_calib_t calib;
} bme280_dev_t;

/* Check the chip id, read the calibration and start continuous measurement.
   The caller holds the I2C mutex. */
int bme280_dev_init(bme280_dev_t *dev, uint8_t addr);

/* Read the 8 data bytes, trying up to `attempts` times. */
int bme280_dev_read_burst(const bme280_dev_t *dev, uint8_t burst[BME280_DATA_LEN], int attempts);

#ifdef __cplusplus
}
#endif

#endif
