#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include "config.h"
#include "secrets.h"

/*
 * 3-Tier Resilient Wi-Fi Manager (Non-Blocking After Boot):
 *   1) Last working network saved in ESP32 flash (via WiFiManager)
 *   2) Fallback list KNOWN_NETWORKS[] from secrets.h (home -> hotspot -> lab)
 *   3) Non-blocking captive portal AP ("SmartAgri-Setup") so a phone can set
 *      a new network anytime WITHOUT reflashing. Hold BOOT (GPIO 0) 3s to open.
 *
 * Crucially, if all Wi-Fi fails, watering continues OFFLINE uninterrupted.
 */
class ResilientWiFi {
public:
  void begin() {
    pinMode(PIN_WIFI_BTN, INPUT_PULLUP);
    WiFi.mode(WIFI_STA);
    // Reduce peak TX current (~300 mA -> ~120 mA) to avoid VIN brownout with pump
    WiFi.setTxPower(WIFI_POWER_11dBm);
    WiFi.setSleep(false); // Disable modem sleep — prevents Blynk heartbeat drops on hotspots
    WiFi.setAutoReconnect(true);

    _wm.setConfigPortalBlocking(false);
    _wm.setConfigPortalTimeout(PORTAL_TIMEOUT_S);
    _wm.setDebugOutput(false);

    if (tryConnectSavedOrKnown()) {
      return;
    }

    Serial.println("[WIFI] No saved/known network reached. Starting setup portal...");
    startPortal();
  }

  void update() {
    checkSetupButton();

    if (_portalActive) {
      _wm.process();
      if (WiFi.status() == WL_CONNECTED) {
        _portalActive = false;
        Serial.printf("[WIFI] Portal configured & connected! SSID: %s | IP: %s\n",
                      WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
      } else if (millis() - _portalStartMs >= (PORTAL_TIMEOUT_S * 1000UL)) {
        _wm.stopConfigPortal();
        _portalActive = false;
        Serial.println("[WIFI] Portal timed out. Continuing OFFLINE (will retry periodically).");
        _lastRetryMs = millis();
      }
      return;
    }

    // Periodic non-blocking reconnect & fallback switching when offline
    if (WiFi.status() != WL_CONNECTED && (millis() - _lastRetryMs >= WIFI_RETRY_INTERVAL_MS)) {
      _lastRetryMs = millis();
      Serial.println("[WIFI] Offline — trying fallback networks...");
      if (!tryConnectNextKnown()) {
        Serial.println("[WIFI] Still offline. Irrigation keeps running locally.");
      }
    }
  }

  bool isConnected() const { return WiFi.status() == WL_CONNECTED; }
  bool isPortalActive() const { return _portalActive; }

  void startPortal() {
    if (_portalActive) return;
    _portalActive = true;
    _portalStartMs = millis();
    Serial.printf("[WIFI] AP '%s' (pass: '%s') -> open http://192.168.4.1\n",
                  PORTAL_AP_NAME, PORTAL_AP_PASS);
    _wm.startConfigPortal(PORTAL_AP_NAME, PORTAL_AP_PASS);
  }

private:
  WiFiManager _wm;
  bool _portalActive = false;
  unsigned long _portalStartMs = 0;
  unsigned long _lastRetryMs = 0;
  unsigned long _btnPressStartMs = 0;
  bool _btnHeld = false;
  size_t _fallbackIdx = 0;

  bool waitForConnect(unsigned long timeoutMs) {
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start < timeoutMs)) {
      delay(150);
    }
    return WiFi.status() == WL_CONNECTED;
  }

  bool isPlaceholder(const char* ssid) {
    return ssid == nullptr || strlen(ssid) == 0 || strncmp(ssid, "YOUR_", 5) == 0;
  }

  bool tryConnectSavedOrKnown() {
    // 1. Try KNOWN_NETWORKS[] in priority order first (so changing secrets.h takes effect immediately!)
    for (size_t i = 0; i < KNOWN_NETWORK_COUNT; i++) {
      if (isPlaceholder(KNOWN_NETWORKS[i].ssid)) continue;
      Serial.printf("[WIFI] Trying known network: %s\n", KNOWN_NETWORKS[i].ssid);
      WiFi.disconnect(false, false);
      WiFi.begin(KNOWN_NETWORKS[i].ssid, KNOWN_NETWORKS[i].password);
      if (waitForConnect(WIFI_CONNECT_TIMEOUT_MS)) {
        WiFi.setSleep(false);
        Serial.printf("[WIFI] Connected to %s | IP: %s | RSSI: %d dBm\n",
                      KNOWN_NETWORKS[i].ssid, WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return true;
      }
    }

    // 2. Fallback to last network saved via WiFiManager portal (NVS)
    String savedSsid = _wm.getWiFiSSID(true);
    if (savedSsid.length() > 0) {
      Serial.printf("[WIFI] Trying saved NVS network: %s\n", savedSsid.c_str());
      WiFi.begin();
      if (waitForConnect(WIFI_CONNECT_TIMEOUT_MS)) {
        WiFi.setSleep(false);
        Serial.printf("[WIFI] Connected! IP: %s | RSSI: %d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return true;
      }
    }
    return false;
  }

  bool tryConnectNextKnown() {
    // Cycle one network per retry interval so loop stays responsive
    if (KNOWN_NETWORK_COUNT == 0) {
      WiFi.reconnect();
      return false;
    }

    size_t checked = 0;
    while (checked < KNOWN_NETWORK_COUNT) {
      const KnownWiFi& net = KNOWN_NETWORKS[_fallbackIdx];
      _fallbackIdx = (_fallbackIdx + 1) % KNOWN_NETWORK_COUNT;
      checked++;
      if (isPlaceholder(net.ssid)) continue;

      Serial.printf("[WIFI] Switching attempt -> %s\n", net.ssid);
      WiFi.disconnect(false, false);
      WiFi.begin(net.ssid, net.password);
      return false; // Result checked on next interval (non-blocking)
    }

    WiFi.reconnect();
    return false;
  }

  void checkSetupButton() {
    if (digitalRead(PIN_WIFI_BTN) == LOW) {
      if (!_btnHeld) {
        _btnHeld = true;
        _btnPressStartMs = millis();
      } else if (!_portalActive && (millis() - _btnPressStartMs >= WIFI_BTN_HOLD_MS)) {
        Serial.println("[WIFI] BOOT button held 3s -> launching setup portal");
        startPortal();
      }
    } else {
      _btnHeld = false;
    }
  }
};
