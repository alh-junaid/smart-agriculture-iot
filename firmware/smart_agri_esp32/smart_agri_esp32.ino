/*
 * Smart Agriculture Solutions — ESP32 Offline-First IoT Drip Irrigation
 *
 * Features:
 *   - Capacitive soil moisture (ADC1), DHT11/DHT22 temp & humidity, rain sensor
 *   - Hysteresis pump control + rain override + max-runtime & sensor-fault safety
 *   - 3-tier resilient Wi-Fi (NVS saved -> KNOWN_NETWORKS[] -> SmartAgri-Setup AP)
 *   - Hold BOOT button (GPIO 0) for 3 seconds anytime to switch Wi-Fi via phone
 *   - Non-blocking Blynk cloud dashboard (works offline seamlessly if Wi-Fi drops)
 */

#include "esp32-hal-cpu.h"

// MUST include secrets.h before BlynkSimpleEsp32.h (defines BLYNK_TEMPLATE_ID, etc.)
#include "secrets.h"
#include "config.h"
#include "sensors.h"
#include "irrigation_ctrl.h"
#include "wifi_manager_helper.h"
#include "cloud_blynk.h"

SensorSuite          g_sensors;
IrrigationController g_ctrl;
ResilientWiFi        g_wifi;
CloudBlynk           g_cloud;

SensorData    g_latestData;
unsigned long g_lastSensorMs = 0;
unsigned long g_lastLedMs    = 0;
bool          g_ledState     = false;

void updateStatusLed() {
  unsigned long interval = 1000UL; // Heartbeat when online & healthy
  if (g_latestData.soilFault)        interval = 150UL;  // Fast blink: fault
  else if (g_wifi.isPortalActive())  interval = 300UL;  // Rapid blink: setup portal open
  else if (!g_wifi.isConnected())    interval = 1500UL; // Slow blink: offline autonomous

  if (millis() - g_lastLedMs >= interval) {
    g_lastLedMs = millis();
    g_ledState = !g_ledState;
    digitalWrite(PIN_STATUS_LED, g_ledState ? HIGH : LOW);
  }
}

void printStatus() {
  Serial.printf("[STAT] Soil:%3d%% (raw:%4d%s) | Rain:%s | ",
                g_latestData.soilPct,
                g_latestData.soilRaw,
                g_latestData.soilFault ? " FAULT" : "",
                g_latestData.rainDetected ? "YES" : "NO ");
  if (g_latestData.dhtValid) {
    Serial.printf("T:%.1fC H:%.1f%% | ", g_latestData.tempC, g_latestData.humidityPct);
  } else {
    Serial.print("DHT:ERR | ");
  }
  Serial.printf("Pump:%s | Thr:%d-%d%% | %s | WiFi:%s(%d) | Blynk:%s\n",
                g_ctrl.isPumpOn() ? "ON " : "OFF",
                g_ctrl.getLowThreshold(),
                g_ctrl.getHighThreshold(),
                g_ctrl.getStatus(),
                g_wifi.isConnected() ? "OK" : (g_wifi.isPortalActive() ? "AP" : "OFF"),
                g_wifi.isConnected() ? WiFi.RSSI() : 0,
                g_cloud.isConnected() ? "OK" : "OFF");
}

void setup() {
  // Lower CPU clock (240 -> 80 MHz) to cut baseline current & avoid VIN brownout
  // when sharing USB 5V power with the relay coil + mini water pump.
  setCpuFrequencyMhz(80);

  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== Smart Agriculture IoT (ESP32) Booting ===");

  pinMode(PIN_STATUS_LED, OUTPUT);

  // Initialize relay safely OFF & load saved threshold first
  g_ctrl.begin();
  g_sensors.begin();

  // Take an immediate initial sensor read so pump logic has valid data at boot
  g_latestData = g_sensors.read();
  g_lastSensorMs = millis();

  // Bring up resilient Wi-Fi (never blocks irrigation forever)
  g_wifi.begin();
  g_cloud.begin();

  printStatus();
}

void loop() {
  // 1. Keep Wi-Fi / setup portal alive (non-blocking)
  g_wifi.update();

  // 2. Read sensors & evaluate pump logic on fixed schedule
  if (millis() - g_lastSensorMs >= SENSOR_READ_INTERVAL_MS) {
    g_lastSensorMs = millis();
    g_latestData = g_sensors.read();
    g_ctrl.update(g_latestData, g_wifi.isConnected());
    printStatus();
  }

  // 3. Keep Blynk synced when Wi-Fi is available (non-blocking)
  // Brief quiet window right after pump startup so Wi-Fi TX & motor inrush don't overlap
  if (millis() - g_ctrl.getLastPumpOnMs() >= 1500UL || !g_ctrl.isPumpOn()) {
    g_cloud.update(g_wifi.isConnected(), g_latestData, g_ctrl);
  }

  // 4. Visual status heartbeat on onboard LED
  updateStatusLed();
}
