#ifndef PINS_H
#define PINS_H
/* Classic ESP32 DevKit pins. Check them against the board before wiring. */
#define PIN_I2C_SDA   21
#define PIN_I2C_SCL   22
#define PIN_LED        2
#define PIN_BUZZER     5
#define PIN_BUTTON     4      /* to GND, internal pull-up, falling edge */
#define PIN_CAN_TX    25      /* to the CAN transceiver TXD */
#define PIN_CAN_RX    26      /* from the CAN transceiver RXD */
#define I2C_SPEED_HZ  400000
#define BUTTON_DEBOUNCE_US 50000
#endif
