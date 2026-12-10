#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==========================================================
// PIN MAPPING (JTAG / JIT Safe)
// NOTE: GPIOs 12, 13, 14, 15 are strictly reserved for JTAG
// ==========================================================

// --- Relay & Solar Mode Indicator ---
const uint8_t RELAY_PIN = 25;          // Output: Power Relay (HIGH = Solar, LOW = Grid)
const uint8_t SOLAR_MODE_LED_PIN = 26; // Output: LED for Solar mode

// --- User Controls ---
const uint8_t TOGGLE_PIN = 34;         // Input: Button to toggle mode (Input-only pin, external pullup)
const uint8_t MANUAL_PIN = 32;         // Input: Auto/Manual Switch (Internal Pulldown, HIGH = Manual)
const uint8_t DEBUG_PIN  = 35;         // Input: HIGH = Emulator/Mock Mode, LOW = Hardware Modbus

// --- Status LEDs ---
const uint8_t RED_LED_PIN   = 27;      // Output: System Error (Active HIGH)
const uint8_t GREEN_LED_PIN = 33;      // Output: Last Comms OK (Active HIGH)
const uint8_t BLUE_LED_PIN  = 4;       // Output: WiFi Status (Blink = Connecting, ON = Connected)

// --- SD Card (VSPI Bus) ---
const uint8_t SD_SCK_PIN  = 18;
const uint8_t SD_MISO_PIN = 19;
const uint8_t SD_MOSI_PIN = 23;
const uint8_t SD_CS_PIN   = 5;

// --- I2C LCD ---
const uint8_t SDA_PIN = 21;
const uint8_t SCL_PIN = 22;
const uint8_t LCD_ADDR = 0x27;         // Common I2C address for 16x2 LCD
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;

// --- Renogy Modbus (Hardware Serial2) ---
const uint8_t RX2_PIN = 16;
const uint8_t TX2_PIN = 17;

// --- Threshold Defaults ---
const float DEFAULT_ON_GRID_THRESHOLD = 23.4f;
const float DEFAULT_ON_SOLAR_THRESHOLD = 25.0f;

// --- MQTT Defaults ---
const char* const DEFAULT_MQTT_SERVER = "299d6fc93f0945089400ce1c143e1ebb.s2.eu.hivemq.cloud";
const uint16_t DEFAULT_MQTT_PORT = 8883;
const char* const DEFAULT_MQTT_USER = "boris_qbf";
const char* const DEFAULT_MQTT_PASS = "mqttReward00";

// --- Periodicities (milliseconds) ---
const int MODBUS_POLLING_PERIOD = 30000; // 30 seconds
const int MQTT_SENDING_PERIOD   = 180000; // 3 minutes

#endif
