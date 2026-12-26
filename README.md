# Smart Agriculture Solutions — ESP32 IoT Drip Irrigation

Low-cost, **offline-first IoT automated drip irrigation** prototype using ESP32, capacitive soil moisture sensing, DHT temperature/humidity sensing, rain detection, relay-controlled mini water pump, resilient Wi-Fi switching, and a **Blynk** mobile/web dashboard.

## Folder Structure

```text
smart-agriculture-iot/
├── README.md                                  # Quick start & project map
├── .gitignore                                 # Keeps Wi-Fi & Blynk secrets out of git
├── docs/
│   ├── Smart_Agriculture_Solutions_Synopsis.pdf
│   ├── implementation-plan.md                 # Phased build, test, and validation plan
│   ├── wiring-and-pinout.md                   # Exact ESP32 GPIO table & power safety
│   └── blynk-setup.md                         # Blynk Free Tier setup (+ Arduino Cloud comparison)
├── firmware/
│   ├── tests/
│   │   └── sensor_calibration/
│   │       └── sensor_calibration.ino         # Bench test & dry/wet soil calibration sketch
│   └── smart_agri_esp32/
│       ├── smart_agri_esp32.ino               # Main non-blocking firmware
│       ├── config.h                           # Pins, thresholds, timers, polarity flags
│       ├── secrets.example.h                  # Copy to secrets.h and fill in your credentials
│       ├── wifi_manager_helper.h              # Saved NVS + fallback list + captive portal
│       ├── sensors.h                          # Averaged ADC1 soil, DHT, rain + fault checks
│       ├── irrigation_ctrl.h                  # Hysteresis, rain override & max-runtime guard
│       └── cloud_blynk.h                      # Non-blocking Blynk dashboard sync & controls
└── data/
    └── trial_log_template.csv                 # Smart Pot vs. Manual Control water-savings log
```

## Quick Start

1. **Wire safely:** Follow [docs/wiring-and-pinout.md](docs/wiring-and-pinout.md). Keep the pump on a **separate 5V USB power supply** with GND shared.
2. **Calibrate sensors first:** Flash `firmware/tests/sensor_calibration/sensor_calibration.ino`, open Serial Monitor at `115200` baud, and record dry/wet soil ADC values.
3. **Configure credentials:**
   ```bash
   cp firmware/smart_agri_esp32/secrets.example.h firmware/smart_agri_esp32/secrets.h
   ```
   Fill in your Blynk Template ID/Name/Auth Token (see [docs/blynk-setup.md](docs/blynk-setup.md)) and your fallback Wi-Fi networks (home, phone hotspot, college lab).
4. **Update `config.h`:** Plug in your measured `SOIL_ADC_DRY`, `SOIL_ADC_WET`, `DHT_TYPE` (`DHT11` or `DHT22`), `RELAY_ACTIVE_LOW`, and `RAIN_ACTIVE_LOW`.
5. **Compile & upload:** Open `firmware/smart_agri_esp32/smart_agri_esp32.ino` in **Arduino IDE** (board: `ESP32 Dev Module`), or use `arduino-cli`:
   ```bash
   arduino-cli compile --fqbn esp32:esp32:esp32 firmware/smart_agri_esp32
   arduino-cli upload -p /dev/cu.usbserial-* --fqbn esp32:esp32:esp32 firmware/smart_agri_esp32
   ```

## Switching Wi-Fi Without Reflashing

The ESP32 uses a 3-tier resilient Wi-Fi strategy (see `wifi_manager_helper.h`):
1. **Last saved Wi-Fi** (stored in ESP32 flash via WiFiManager).
2. **Fallback known networks list** (`KNOWN_NETWORKS[]` in `secrets.h`) — automatically tries home → phone hotspot → lab Wi-Fi in order.
3. **Captive portal fallback (`SmartAgri-Setup`)** — if none connect (or if you **hold the ESP32 `BOOT` button for 3 seconds**), connect your phone to the `SmartAgri-Setup` hotspot to pick a new Wi-Fi network. It times out after 2 minutes and keeps watering **offline** while retrying Wi-Fi every 30 seconds in the background.

## Installed Libraries Used

- `esp32:esp32` board core
- `Blynk` (1.4.0+)
- `DHT sensor library` + `Adafruit Unified Sensor`
- `WiFiManager` (by tzapu, 2.0.17+)
