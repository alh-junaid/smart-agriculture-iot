# Wiring & Pinout Guide (ESP32 DevKit V1)

> **Critical Safety Rule:** ESP32 GPIOs are **3.3V ONLY (NOT 5V tolerant)**. Power sensors from **3.3V** whenever supported so analog/digital outputs stay safely within 0–3.3V. Always power the water pump from a **separate 5V USB supply**, never directly from the ESP32 board.

## 1. Exact GPIO Pin Mapping (All Signal Pins on One Side!)

All 4 external signal wires sit on the **exact same (left) side** (with the USB port pointing down) on both **30-pin** and **38-pin** ESP32 DevKit boards—so you can plug the ESP32 into a single breadboard without needing the opposite side for signals.

| Component | Module Pin | ESP32 Pin *(Left Side)* | Notes |
| :--- | :--- | :--- | :--- |
| **Soil Moisture Sensor** *(capacitive v1.2 / resistive)* | `AOUT` | **`GPIO 32`** | **ADC1_CH4** (safe with Wi-Fi active!) |
| | `VCC` / `GND` | `3V3` / `GND` | Keeps analog output safely ≤ 3.3V |
| **DHT11 / DHT22 Sensor** | `DATA` | **`GPIO 33`** | Full bidirectional I/O (use 10 kΩ pull-up to `3V3` if bare 4-pin sensor) |
| | `VCC` / `GND` | `3V3` / `GND` | Works cleanly at 3.3V |
| **Rain Drop Sensor** *(LM393 module)* | `DO` | **`GPIO 34`** | Input-only digital rain trigger (`LOW` = Rain on most modules; onboard pull-up) |
| | `AO` *(optional)* | `GPIO 35` | Spare ADC1 pin on the same side |
| | `VCC` / `GND` | `3V3` / `GND` | Safe 3.3V logic output |
| **1-Ch 5V Relay Module** | `IN` | **`GPIO 26`** *(via `1N4007` diode)* | **Anode (no stripe) → Relay `IN`**, **Cathode (silver stripe) → `GPIO 26`** (eliminates 5V→3.3V leakage that latches Active-LOW relays ON!) |
| | `VCC` / `GND` | **`VIN` (5V)** / `GND` | Keeps coil load off ESP32’s `3.3V` regulator (prevents brownout resets) |
| **Status LED** *(on-board)* | — | `GPIO 2` | Built-in blue LED (no breadboard pin needed) |
| **Wi-Fi Setup Button** *(on-board)* | — | `GPIO 0` | Built-in `BOOT` button — hold **3 s** to open `SmartAgri-Setup` |

**Physical Left-Side Pin Order (USB port facing DOWN):**
`EN` → `VP(36)` → `VN(39)` → **`34 (Rain)`** → `35 (spare ADC)` → **`32 (Soil)`** → **`33 (DHT)`** → `25 (spare)` → **`26 (Relay)`** → `27 (spare)` → `14` → `12` → `13` → **`GND`** → **`VIN (5V)`**

> **Note on `3V3`:** On a 38-pin ESP32 DevKitC, `3V3` is right at the top of this same left side. On a 30-pin DOIT DevKit V1, `3V3` is on the opposite side (bottom pin)—you can bring it over with a single jumper wire tucked before pressing the board into the breadboard, or use an external 3.3V rail.
>
> **Why GPIO 32?** On ESP32, **ADC2 pins cannot read analog values reliably while Wi-Fi is ON**. `GPIO 32` is **ADC1**, so readings stay rock-solid with Wi-Fi and Blynk active.

## 2. Pump & Relay Power Wiring (Separate Supply!)

```text
  [Separate 5V USB Charger / Power Bank]
        (+) 5V ──────────────────► Relay [COM]
                                   Relay [NO] ──────► (+) Mini Water Pump (5V DC)
        (-) GND ──┬─────────────────────────────────► (-) Mini Water Pump (5V DC)
                  │
                  └─► ESP32 [GND]  (common ground reference)
```

> **Relay Trigger Note:** Most 5V blue optocoupled relay modules are **Active LOW** (`LOW` = pump ON, `HIGH` = pump OFF). Some boards work reliably when `IN` is driven by 3.3V; if your relay LED lights up but the coil does not *click*, check whether `VCC` is getting full 5V from `VIN` or use a small NPN transistor (e.g., 2N2222) driver on `IN`.

## 3. Pre-Power Checklist
- [ ] Double-check `3V3` vs `VIN` (5V) — never connect 5V sensor output to an ESP32 pin.
- [ ] Ensure **no bare metal shorts** on breadboard or solder joints.
- [ ] Seal the **top electronic edge** of the capacitive soil sensor with silicone/epoxy/tape before putting it near soil.
- [ ] Keep the pump **submerged in water** before switching the relay ON (never run it dry).
- [ ] Place a small **drip loop** in sensor cables so water cannot run down wires onto the ESP32.
