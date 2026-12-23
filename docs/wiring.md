# Wiring

Drawing: [`wiring.svg`](wiring.svg). Pins are the ones used in `ports/esp32/main/pins.h`.

| Signal | ESP32 pin | Goes to | Note |
|---|---|---|---|
| I2C SDA | GPIO21 | BME280 SDI, OLED SDA | 4.7 k pull-up to 3V3 (many modules have it) |
| I2C SCL | GPIO22 | BME280 SCK, OLED SCL | 400 kHz |
| BME280 SDO | GND | | address 0x76 (to VDDIO it would be 0x77) |
| Power | 3V3 | BME280, OLED | the BME280 takes 1.71 to 3.6 V: never 5 V |
| LED | GPIO2 | LED with resistor | the on-board LED also works |
| Buzzer | GPIO5 | active buzzer through a transistor | |
| Button | GPIO4 | switch to GND | internal pull-up, interrupt on the falling edge |
| CAN TX | GPIO25 | transceiver TXD | use a 3.3 V transceiver |
| CAN RX | GPIO26 | transceiver RXD | |

These pins are a proposal from reading about the classic DevKit; confirm them against the real board before powering it.
