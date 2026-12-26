#pragma once

#include <Arduino.h>
#include <BlynkSimpleEsp32.h>
#include "config.h"
#include "sensors.h"
#include "irrigation_ctrl.h"

// Virtual pin mapping (must match docs/blynk-setup.md)
#define VPIN_SOIL_PCT    V0
#define VPIN_TEMP_C      V1
#define VPIN_HUM_PCT     V2
#define VPIN_RAIN        V3
#define VPIN_PUMP_STATE  V4
#define VPIN_AUTO_MODE   V5
#define VPIN_MANUAL_PUMP V6
#define VPIN_LOW_THR     V7
#define VPIN_STATUS      V8

// External pointer so Blynk callbacks can update the controller cleanly
extern IrrigationController g_ctrl;

// Guard against placeholder token preventing noisy connection spam
inline bool hasValidBlynkToken() {
  return strlen(BLYNK_AUTH_TOKEN) > 10 &&
         strncmp(BLYNK_AUTH_TOKEN, "YOUR_", 5) != 0;
}

BLYNK_CONNECTED() {
  Serial.println("[BLYNK] Connected to cloud! Syncing controls...");
  // Sync ONLY — do not overwrite Blynk right after syncVirtual() (causes race)
  Blynk.syncVirtual(VPIN_AUTO_MODE, VPIN_LOW_THR);
}

BLYNK_WRITE(VPIN_AUTO_MODE) {
  int raw = param.asInt();
  bool autoOn = (raw == 1);
  g_ctrl.setAutoMode(autoOn);
  Serial.printf("[BLYNK] V5 Auto Mode raw=%d (%s) -> %s\n",
                raw, param.asStr(), autoOn ? "ON" : "OFF");
}

BLYNK_WRITE(VPIN_MANUAL_PUMP) {
  int raw = param.asInt();
  bool pumpOn = (raw == 1);
  g_ctrl.setManualPump(pumpOn);
  Serial.printf("[BLYNK] V6 Manual Pump raw=%d (%s) -> %s\n",
                raw, param.asStr(), pumpOn ? "ON" : "OFF");
}

BLYNK_WRITE(VPIN_LOW_THR) {
  int thr = param.asInt();
  g_ctrl.setLowThreshold(thr);
  Serial.printf("[BLYNK] Low Threshold -> %d%% (High: %d%%)\n",
                g_ctrl.getLowThreshold(), g_ctrl.getHighThreshold());
}

class CloudBlynk {
public:
  void begin() {
    if (!hasValidBlynkToken()) {
      Serial.println("[BLYNK] Placeholder token in secrets.h — running offline only.");
      return;
    }
    // IMPORTANT: Blynk.config() does NOT block (unlike Blynk.begin())
    Blynk.config(BLYNK_AUTH_TOKEN);
    _enabled = true;
  }

  void update(bool wifiConnected, const SensorData& data, const IrrigationController& ctrl) {
    if (!_enabled || !wifiConnected) return;

    if (Blynk.connected()) {
      Blynk.run();
      if (millis() - _lastPushMs >= BLYNK_PUSH_INTERVAL_MS) {
        _lastPushMs = millis();
        pushTelemetry(data, ctrl);
      }
    } else if (millis() - _lastConnAttemptMs >= 15000UL) {
      _lastConnAttemptMs = millis();
      Serial.println("[BLYNK] Connecting to cloud...");
      Blynk.connect(3000); // Allow slower phone/campus hotspots to finish handshake
    }
  }

  bool isConnected() const { return _enabled && Blynk.connected(); }

private:
  bool _enabled = false;
  unsigned long _lastPushMs = 0;
  unsigned long _lastConnAttemptMs = 0;

  void pushTelemetry(const SensorData& d, const IrrigationController& ctrl) {
    Blynk.virtualWrite(VPIN_SOIL_PCT,   d.soilPct);
    if (d.dhtValid) {
      Blynk.virtualWrite(VPIN_TEMP_C,   d.tempC);
      Blynk.virtualWrite(VPIN_HUM_PCT,  static_cast<int>(roundf(d.humidityPct)));
    }
    Blynk.virtualWrite(VPIN_RAIN,       d.rainDetected ? 1 : 0);
    Blynk.virtualWrite(VPIN_PUMP_STATE, ctrl.isPumpOn() ? 1 : 0);
    Blynk.virtualWrite(VPIN_STATUS,     ctrl.getStatus());
  }
};
