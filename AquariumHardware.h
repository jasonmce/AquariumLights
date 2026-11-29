#ifndef AQUARIUM_HARDWARE_H
#define AQUARIUM_HARDWARE_H

#include <Arduino.h>

// ESP8266 raw GPIO numbers. Board labels below are for LOLIN D1 mini / D1 R2.
namespace AquariumHardware {
constexpr uint8_t LED_DATA_PIN = 2;     // D4: preserve the working LED wiring
constexpr uint16_t LED_COUNT = 180;
constexpr uint8_t TEMPERATURE_PIN = 14; // D5: DS18B20 DQ, 4.7k pull-up to 3.3V
constexpr uint8_t OLED_SDA_PIN = 4;     // D2
constexpr uint8_t OLED_SCL_PIN = 5;     // D1
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr bool TEMPERATURE_FAHRENHEIT = true;
static_assert(LED_DATA_PIN != TEMPERATURE_PIN && LED_DATA_PIN != OLED_SDA_PIN &&
              LED_DATA_PIN != OLED_SCL_PIN && TEMPERATURE_PIN != OLED_SDA_PIN &&
              TEMPERATURE_PIN != OLED_SCL_PIN && OLED_SDA_PIN != OLED_SCL_PIN,
              "Aquarium devices must use distinct GPIO pins");
}
#endif
