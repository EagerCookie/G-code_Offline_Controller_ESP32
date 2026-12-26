#pragma once
#include <Arduino.h>
// Screen (TFT_eSPI) - configured via platformio.ini build_flags, reference only here:
// TFT_MISO 19, TFT_MOSI 23, TFT_SCLK 18, TFT_CS 13, TFT_DC 14, TFT_RST 12, TOUCH_CS 27

// microSD card - shares VSPI bus (18/19/23) with the screen and touch, has its own CS
constexpr uint8_t SD_CS_PIN = 26;

// CH376S USB host module (unused when ENABLE_CH376_USB == 0)
constexpr uint8_t CH376_CS_PIN = 255;
constexpr uint8_t CH376_INT_PIN = 255;

constexpr uint8_t GRBL_RX_PIN = 16;
constexpr uint8_t GRBL_TX_PIN = 17;

constexpr int8_t TFT_BACKLIGHT_PIN = 25;

// Active 2-pin buzzer via NPN driver (active HIGH)
constexpr int8_t BUZZER_PIN = 32;

// WS2812 status LED (single addressable RGB LED on free non-strapping GPIO 33)
constexpr uint8_t WS2812_PIN = 33;

// Hardware interlock input for Wi-Fi OTA (Schottky cathode to GRBL RESET, anode to GPIO 4)
constexpr uint8_t OTA_RESET_SENSE_PIN = 4;