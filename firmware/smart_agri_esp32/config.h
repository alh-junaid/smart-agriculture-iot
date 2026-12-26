#pragma once

#include <Arduino.h>
#include <DHT.h>

// ---------------- Pin Mapping (ESP32 DevKit V1 — Single Side!) ----------------
// ALL 4 signal pins are on the SAME (left) side of both 30-pin & 38-pin ESP32 boards,
// right alongside GND and VIN (5V), so it fits cleanly on a single breadboard.
// NOTE: Keep analog inputs on ADC1 (GPIO 32-39) so Wi-Fi never breaks readings.
constexpr uint8_t PIN_SOIL_ADC    = 32;  // Soil moisture AOUT (ADC1_CH4, safe with Wi-Fi)
constexpr uint8_t PIN_DHT         = 33;  // DHT11 DATA (matches your breadboard wiring!)
constexpr uint8_t PIN_RAIN_DO     = 34;  // Rain sensor DO (input-only; module has pull-up)
constexpr uint8_t PIN_RELAY       = 26;  // 1-Ch relay IN (clean boot, no glitch)
constexpr uint8_t PIN_STATUS_LED  = 2;   // Built-in blue LED (on-board, no breadboard pin)
constexpr uint8_t PIN_WIFI_BTN    = 0;   // Built-in BOOT button (on-board, hold 3s -> setup AP)

// ---------------- Sensor Configuration ----------------
#define DHT_TYPE DHT11                   // Change to DHT22 if using white DHT22
constexpr bool RAIN_ACTIVE_LOW  = true;  // Most LM393 rain modules output LOW when wet
constexpr bool RELAY_ACTIVE_LOW = true;  // 5V Active-LOW relay (uses High-Z INPUT for clean OFF!)

// Calibrated directly from live hardware readings on GPIO 32!
// Dry air / completely dry soil -> ~4095 (0%); submerged in water -> ~1109-1156 (100%)
constexpr int SOIL_ADC_DRY = 4095;       // Raw ADC at 0% (dry)
constexpr int SOIL_ADC_WET = 1150;       // Raw ADC at 100% (wet)

// Sanity bounds: resistive probes legitimately hit 4095 when completely dry,
// so keep FAULT_HIGH above 4095 to avoid false SENSOR FAULT cutoffs.
constexpr int SOIL_ADC_FAULT_LOW  = 100;
constexpr int SOIL_ADC_FAULT_HIGH = 4200;
constexpr uint8_t SOIL_SAMPLES    = 15;

// ---------------- Irrigation Control Defaults ----------------
constexpr int DEFAULT_MOISTURE_LOW_PCT  = 35;  // Pump ON below this (%)
constexpr int HYSTERESIS_GAP_PCT        = 25;  // Pump OFF at low + gap (e.g., 35+25 = 60%)
constexpr int MIN_THRESHOLD_PCT         = 10;
constexpr int MAX_THRESHOLD_PCT         = 65;

// Safety timers (prevents flooding / dry-run pump burn)
constexpr unsigned long PUMP_MAX_RUNTIME_MS = 15000UL;  // 15 s max per cycle (demo pot)
constexpr unsigned long PUMP_COOLDOWN_MS    = 30000UL;  // 30 s cooldown after max runtime
constexpr unsigned long PUMP_MIN_DWELL_MS   = 5000UL;   // Prevent rapid ON/OFF chatter

// ---------------- Loop Intervals (Non-Blocking) ----------------
constexpr unsigned long SENSOR_READ_INTERVAL_MS = 2000UL;
constexpr unsigned long BLYNK_PUSH_INTERVAL_MS  = 5000UL;
constexpr unsigned long WIFI_RETRY_INTERVAL_MS  = 30000UL;
constexpr unsigned long WIFI_BTN_HOLD_MS        = 3000UL;

// ---------------- Captive Portal (Wi-Fi Setup AP) ----------------
constexpr char PORTAL_AP_NAME[] = "SmartAgri-Setup";
constexpr char PORTAL_AP_PASS[] = "smartagri123"; // Min 8 chars for WPA2
constexpr uint16_t PORTAL_TIMEOUT_S = 120;        // Close portal after 2 min & run offline
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 6000UL;
