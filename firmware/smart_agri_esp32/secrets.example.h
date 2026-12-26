#pragma once

// Copy this file to `secrets.h` (which is gitignored) and fill in real values.
// NEVER commit `secrets.h` with real passwords or tokens!

// ---------- Blynk Cloud Credentials ----------
// Get these from https://blynk.cloud -> Templates / Devices
#define BLYNK_TEMPLATE_ID   "TMPLxxxxxxxx"
#define BLYNK_TEMPLATE_NAME "Smart Agriculture"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN_HERE"

// ---------- Fallback Wi-Fi Networks ----------
// Tried automatically in order if the last saved WiFiManager network is unavailable.
// Example: Home Wi-Fi -> Phone Hotspot -> College Lab Wi-Fi
struct KnownWiFi {
  const char* ssid;
  const char* password;
};

constexpr KnownWiFi KNOWN_NETWORKS[] = {
  { "YOUR_PRIMARY_WIFI_SSID", "YOUR_PRIMARY_WIFI_PASSWORD" },
  { "YOUR_PHONE_HOTSPOT",     "YOUR_HOTSPOT_PASSWORD"      },
  // { "COLLEGE_LAB_WIFI",    "LAB_PASSWORD"               },
};

constexpr size_t KNOWN_NETWORK_COUNT = sizeof(KNOWN_NETWORKS) / sizeof(KNOWN_NETWORKS[0]);
