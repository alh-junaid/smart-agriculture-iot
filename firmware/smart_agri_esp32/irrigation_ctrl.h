#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "sensors.h"

/*
 * Fail-safe, hysteresis-based irrigation controller:
 *   - Initializes relay OFF immediately on boot
 *   - Auto Mode: ON below lowThreshold, OFF at (lowThreshold + HYSTERESIS_GAP_PCT)
 *   - Rain Override: forces pump OFF during rainfall
 *   - Sensor Fault: forces pump OFF if soil probe is disconnected/shorted
 *   - Max Runtime + Cooldown: prevents flooding or dry-run pump damage
 *   - Persists lowThreshold in ESP32 NVS across reboots
 */
class IrrigationController {
public:
  void begin() {
    applyRelay(false);

    _prefs.begin("smartagri", false);
    _lowThresholdPct = constrain(
      _prefs.getInt("lowThr", DEFAULT_MOISTURE_LOW_PCT),
      MIN_THRESHOLD_PCT,
      MAX_THRESHOLD_PCT
    );
  }

  void setAutoMode(bool autoOn) {
    _autoMode = autoOn;
    if (!_autoMode) {
      // Drop into manual safely OFF until explicitly toggled
      _manualPumpCmd = false;
    }
  }

  void setManualPump(bool on) {
    _manualPumpCmd = on;
  }

  void setLowThreshold(int pct) {
    int clamped = constrain(pct, MIN_THRESHOLD_PCT, MAX_THRESHOLD_PCT);
    if (clamped != _lowThresholdPct) {
      _lowThresholdPct = clamped;
      _prefs.putInt("lowThr", _lowThresholdPct);
    }
  }

  bool isAutoMode() const            { return _autoMode; }
  bool isPumpOn() const              { return _pumpOn; }
  unsigned long getLastPumpOnMs() const { return _lastPumpOnMs; }
  int getLowThreshold() const        { return _lowThresholdPct; }
  int getHighThreshold() const { return min(95, _lowThresholdPct + HYSTERESIS_GAP_PCT); }
  const char* getStatus() const { return _statusText; }

  void update(const SensorData& d, bool wifiConnected) {
    unsigned long now = millis();

    // Active cooldown after hitting max runtime
    if (_inCooldown) {
      if (now - _cooldownStartMs >= PUMP_COOLDOWN_MS) {
        _inCooldown = false;
      } else {
        setPump(false);
        _statusText = "MAX RUN COOL";
        return;
      }
    }

    // Hard safety cutoff: sensor fault always shuts pump OFF
    if (_autoMode && d.soilFault) {
      setPump(false);
      _statusText = "SENSOR FAULT";
      return;
    }

    // Hard safety cutoff: rain always pauses automatic watering
    if (_autoMode && d.rainDetected) {
      setPump(false);
      _statusText = "RAIN HOLD";
      return;
    }

    // Enforce max continuous pump runtime in BOTH auto and manual modes
    if (_pumpOn && (now - _lastSwitchMs >= PUMP_MAX_RUNTIME_MS)) {
      setPump(false);
      _inCooldown = true;
      _cooldownStartMs = now;
      _statusText = "MAX RUN COOL";
      return;
    }

    bool desiredOn = _pumpOn;
    if (_autoMode) {
      int highThr = getHighThreshold();
      if (!_pumpOn && d.soilPct < _lowThresholdPct) {
        desiredOn = true;
      } else if (_pumpOn && d.soilPct >= highThr) {
        desiredOn = false;
      }
    } else {
      desiredOn = _manualPumpCmd;
    }

    // Minimum dwell guard against relay chatter
    if (desiredOn != _pumpOn && (now - _lastSwitchMs >= PUMP_MIN_DWELL_MS || !desiredOn)) {
      setPump(desiredOn);
    }

    if (!wifiConnected) {
      _statusText = _autoMode ? "OFFLINE AUTO" : "OFFLINE MAN";
    } else {
      _statusText = _autoMode ? "AUTO OK" : "MANUAL";
    }
  }

private:
  Preferences _prefs;
  bool _autoMode = true;
  bool _manualPumpCmd = false;
  bool _pumpOn = false;
  bool _inCooldown = false;
  int _lowThresholdPct = DEFAULT_MOISTURE_LOW_PCT;
  unsigned long _lastSwitchMs = 0;
  unsigned long _lastPumpOnMs = 0;
  unsigned long _cooldownStartMs = 0;
  const char* _statusText = "BOOT";

  void setPump(bool on) {
    if (on == _pumpOn) return;
    _pumpOn = on;
    _lastSwitchMs = millis();
    if (on) _lastPumpOnMs = _lastSwitchMs;
    applyRelay(on);
    Serial.printf("[PUMP] -> %s\n", on ? "ON" : "OFF");
  }

  void applyRelay(bool on) {
    if (RELAY_ACTIVE_LOW) {
      if (on) {
        pinMode(PIN_RELAY, OUTPUT);
        digitalWrite(PIN_RELAY, LOW);
      } else {
        // High-Z (INPUT) breaks the 5V -> 3.3V leakage path that keeps
        // standard 5V Active-LOW relay modules stuck ON with ESP32 HIGH (3.3V).
        pinMode(PIN_RELAY, INPUT);
      }
    } else {
      pinMode(PIN_RELAY, OUTPUT);
      digitalWrite(PIN_RELAY, on ? HIGH : LOW);
    }
  }
};
