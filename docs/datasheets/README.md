# Datasheets

The vendor PDFs are not copied here: they are copyrighted documents and the
repository only needs to point to them. This file records which revision was
read and what was taken from it.

| Part | Document | Revision read |
|---|---|---|
| BME280 | Bosch Sensortec, BME280 data sheet (BST-BME280-DS001) | 1.23 |
| ESP32-WROOM-32 | Espressif, ESP32-WROOM-32 datasheet | 3.8 (not read in depth yet) |
| SSD1306 | Solomon Systech controller datasheet | not read yet |

## BME280, what the code relies on

- supply 1.71 V to 3.6 V (do not connect to 5 V)
- I2C address 0x76 (SDO to GND) or 0x77 (SDO to VDDIO)
- chip id register 0xD0 reads 0x60
- calibration: 0x88..0xA1 and 0xE1..0xE7
- measurement burst: 0xF7..0xFE (pressure, temperature, humidity, 20/20/16 bit)
- accuracy: +-0.5 C (0 to 65 C), +-1 hPa, +-3 %RH
- compensation formulas in 32 and 64 bit integer arithmetic, section 4.2.3

The ESP32-WROOM-32 datasheet marks the module as not recommended for new designs; check its successor before buying a board.
