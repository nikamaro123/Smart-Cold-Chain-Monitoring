#pragma once

// Pins (ESP32 DevKit)
#define SDA_PIN 21
#define SCL_PIN 22
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define LED_PIN 2
#define BTN_PIN 27

// I2C Addresses
#define LCD_ADDR_PRIMARY   0x27
#define LCD_ADDR_SECONDARY 0x3F
#define LCD_COLS 16
#define LCD_ROWS 2

#define MPU_ADDR       0x68
#define MPU_WHO_AM_I   0x75
#define MPU_PWR_MGMT_1 0x6B
#define MPU_ACCEL_X_H  0x3B

// Cold-chain thresholds
static const float TEMP_MIN_C      = 2.0f;
static const float TEMP_MAX_C      = 8.0f;
static const float SHOCK_DELTA_G   = 0.45f;
static const float ACCEL_LSB_PER_G = 16384.0f;

// Timing (ms)
static const unsigned long I2C_CLOCK_HZ     = 100000UL;
static const unsigned long DHT_INTERVAL_MS  = 2000UL;
static const unsigned long UI_INTERVAL_MS   = 1000UL;
static const unsigned long BTN_DEBOUNCE_MS  = 50UL;
static const unsigned long BTN_LONG_PRESS_MS = 800UL;