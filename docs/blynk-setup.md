# Dashboard Selection & Blynk Setup Guide

## Blynk vs. Arduino IoT Cloud (Free Tier Comparison)

| Feature | **Blynk (Recommended)** | Arduino IoT Cloud |
| :--- | :--- | :--- |
| Free Devices | 2 devices | 2 devices |
| Free Variables / Datastreams | **10 datastreams** | 5 variables *(tight!)* |
| Mobile App Quality | Polished gauges, switches, charts | Good, simpler |
| Fits Our Signals? | **Yes — plenty of headroom** (moisture, raw ADC, temp, humidity, rain, pump, auto/manual, threshold slider, fault) | Barely (exactly 5 vars: moisture, temp, humidity, rain, pump — no room for Auto/Manual or threshold slider!) |
| Custom Wi-Fi Fallback (`WiFiManager`) | **Clean, non-blocking** | Generated loop conflicts with custom portals |
| Extra Cost | **₹0** | ₹0 |

**Verdict:** Use **Blynk (Free Tier)**. Everything is kept modular in `firmware/smart_agri_esp32/cloud_blynk.h`, so switching platforms later is easy if ever needed.

---

## Step-by-Step Blynk Setup (Takes ~5 Minutes)

### 1. Create Account & Template
1. Go to [https://blynk.cloud](https://blynk.cloud) and create a free account.
2. Click **Templates** → **+ New Template**:
   - Name: `Smart Agriculture`
   - Hardware: `ESP32`
   - Connection Type: `WiFi`
3. Copy the generated `BLYNK_TEMPLATE_ID` and `BLYNK_TEMPLATE_NAME` from the template info box.

### 2. Add Datastreams (Must Match `cloud_blynk.h`)
Open the **Datastreams** tab → **+ New Datastream → Virtual Pin**:

| Virtual Pin | Name | Data Type | Unit / Range | Default | Role |
| :---: | :--- | :--- | :--- | :---: | :--- |
| **`V0`** | Soil Moisture | Integer | `%`, `0–100` | `0` | Read-only gauge/chart |
| **`V1`** | Temperature | Double | `°C`, `-10–60` | `0` | Read-only readout/chart |
| **`V2`** | Humidity | Double | `%`, `0–100` | `0` | Read-only readout/chart |
| **`V3`** | Rain Detected | Integer | `0–1` (`0`=Dry, `1`=Rain) | `0` | Read-only LED/label |
| **`V4`** | Pump State | Integer | `0–1` (`0`=OFF, `1`=ON) | `0` | Read-only status LED |
| **`V5`** | Auto Mode | Integer | `0–1` (`0`=Manual, `1`=Auto) | `1` | Toggle switch |
| **`V6`** | Manual Pump | Integer | `0–1` (`0`=OFF, `1`=ON) | `0` | Switch *(works only when Auto=0)* |
| **`V7`** | Low Threshold | Integer | `%`, `10–60` | `35` | Slider — pump ON below this |
| **`V8`** | System Status | String | text | `"OK"` | Shows `OK`, `RAIN HOLD`, `MAX RUN`, `FAULT`, `OFFLINE` |

*(Uses 9 of 10 free datastreams, leaving `V9` spare for e.g. Wi-Fi RSSI or raw ADC during calibration.)*

### 3. Build Web & Mobile Dashboard Widgets
- **Gauge** → `V0` (Soil Moisture %)
- **Value Displays / Charts** → `V1` (Temp °C), `V2` (Humidity %)
- **LED Indicators** → `V3` (Rain), `V4` (Pump State)
- **Switches** → `V5` (Auto Mode), `V6` (Manual Pump)
- **Slider** → `V7` (Low Threshold %)
- **Label** → `V8` (System Status)

Save the template, then go to **Devices → + New Device → From Template → Smart Agriculture**, and copy the **`BLYNK_AUTH_TOKEN`** into your local `firmware/smart_agri_esp32/secrets.h`.
