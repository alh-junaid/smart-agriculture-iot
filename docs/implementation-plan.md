# Implementation Plan — Smart Agriculture Solutions (ESP32 IoT)

A practical, step-by-step hardware & software bring-up plan using the exact components you already have: **ESP32, capacitive/soil moisture sensor, rain sensor, DHT (11/22), 1-ch relay, and mini water pump**.

## Phase 0 — Environment & Repo Setup *(Done)*
- Dedicated workspace at `Desktop/Worksapce/smart-agriculture-iot`.
- `.gitignore` configured so Wi-Fi passwords and Blynk auth tokens (`secrets.h`) never get committed.
- Verified `esp32:esp32` core, `Blynk`, `DHT sensor library`, and `WiFiManager` are installed.
- Dashboard choice locked: **Blynk (Free Tier)** *(see `blynk-setup.md` for why it beats Arduino Cloud Free Tier for this project)*.

## Phase 1 — Hardware Verification & Sensor Calibration (Day 1)
1. **Check sensor hardware before powering:**
   - Confirm whether your DHT is **DHT11** (blue housing) or **DHT22** (white housing) and set `DHT_TYPE` in `config.h`.
   - Confirm whether your soil sensor is **capacitive v1.2** (recommended) and seal the top electronics edge with silicone/tape so water never enters.
   - Check your relay trigger voltage (`Active LOW` vs `Active HIGH`) and pump voltage (`5V` vs `12V`).
2. **Wire sensors only (no pump yet)** per `docs/wiring-and-pinout.md`.
3. **Run `firmware/tests/sensor_calibration/sensor_calibration.ino`:**
   - Open Serial Monitor at `115200` baud.
   - Record raw soil ADC in **open dry air / dry soil** → `SOIL_ADC_DRY`.
   - Record raw soil ADC in **fully wet soil / cup of water (probe line only!)** → `SOIL_ADC_WET`.
   - Breathe on the DHT or test room temp/humidity to confirm valid readings.
   - Put a few drops of water on the rain sensor pad and adjust the blue potentiometer until `RAIN` flips cleanly.
   - Test relay click ON/OFF via Serial commands (`1` = ON, `0` = OFF) **without the pump submerged/running dry**.

**Exit Gate:** Accurate soil %, valid temp/humidity, reliable rain detection, clean relay click.

## Phase 2 — Safe Power & Pump Bench Test (Day 2)
1. Connect the **water pump to its own separate 5V USB charger/power bank** through the relay's `COM` / `NO` terminals (never power the pump from ESP32's `3V3` or `5V` pin).
2. Share **GND** between the ESP32 and relay module as required.
3. Attach silicone tubing and place the pump in a water bottle (**never run the pump dry**).
4. Verify relay ON/OFF does **not** reset the ESP32 in Serial Monitor (watch for brownout messages).

**Exit Gate:** Pump starts and stops reliably with zero ESP32 resets.

## Phase 3 — Blynk Dashboard & Resilient Wi-Fi Setup (Day 2–3)
1. Create the free Blynk template & 9 datastreams using `docs/blynk-setup.md`.
2. Copy `secrets.example.h` → `secrets.h` and enter:
   - `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, `BLYNK_AUTH_TOKEN`
   - 2–3 fallback networks in `KNOWN_NETWORKS[]` (e.g., Home Wi-Fi, Phone Hotspot, College Lab Wi-Fi).
3. Update `config.h` with your calibrated `SOIL_ADC_DRY` / `SOIL_ADC_WET` and polarity flags.
4. Flash `firmware/smart_agri_esp32/smart_agri_esp32.ino`.
5. **Test Wi-Fi switching:**
   - Boot with primary Wi-Fi ON → connects automatically.
   - Turn off primary Wi-Fi and reboot → falls back to secondary hotspot automatically.
   - Turn off all known Wi-Fi (or hold `BOOT` button 3 s) → opens `SmartAgri-Setup` captive portal; verify you can configure a brand-new Wi-Fi from your phone without reflashing.
   - Confirm watering **still triggers locally** even while Wi-Fi is completely off.

**Exit Gate:** Live data updates in Blynk app/web AND automatic pump works offline.

## Phase 4 — Logic & Safety Verification (Day 3–4)
Test every edge case on the bench before leaving it unattended with a plant:
- **Hysteresis:** Moisture `< 35%` turns pump ON; rising to `45%` keeps it ON; reaching `≥ 60%` turns it OFF (zero relay chatter).
- **Rain Override:** Wetting the rain sensor immediately turns the pump OFF and shows `Rain: YES` in Blynk.
- **Max Runtime Guard:** Simulate stuck-dry sensor — pump automatically cuts off after `PUMP_MAX_RUNTIME_MS` (default 15 s for demo pot) and enters cooldown so it can never flood the pot or burn the pump.
- **Sensor Fault Safe-State:** Disconnect the soil sensor wire — reading falls out of range, controller forces **pump OFF** and logs a fault flag.
- **Manual Override (Demo):** Flip `Auto Mode` OFF in Blynk, toggle `Manual Pump` ON/OFF for faculty demo, then switch back to `Auto Mode`.

**Exit Gate:** All 5 safety cases pass.

## Phase 5 — Controlled Dual-Pot Trial & Documentation (Days 5–14)
1. Set up two identical pots (same soil & plant type):
   - **Pot A (Smart Drip):** Automated ESP32 + drip tubing fed from a **marked 2 L bottle**.
   - **Pot B (Manual Control):** Watered manually on a fixed schedule from an identical **marked 2 L bottle**.
2. Log daily readings in `data/trial_log_template.csv` (or export from Blynk).
3. Calculate final results:
   $$\text{Water Saved (\%)} = \frac{\text{Manual Water (mL)} - \text{Smart Water (mL)}}{\text{Manual Water (mL)}} \times 100$$
4. Plot 2 clean graphs for the final review PPT:
   - Soil Moisture (%) vs. Time (showing pump ON/OFF cycles keeping root zone in target band).
   - Cumulative Water Used: Smart Drip vs. Manual Control.
5. Tag a clean git release (`v1.0-demo`) once everything is verified.

## Best Practices Built Into This Project
- **No hardcoded single Wi-Fi lock-in:** Saved NVS credentials + fallback list + `BOOT`-button captive portal (`SmartAgri-Setup`).
- **Offline-first & non-blocking:** No `delay()` calls in the control loop; Wi-Fi/Blynk downtime never pauses moisture monitoring or pump safety.
- **ADC1-only analog pins:** Uses GPIO 34 (ADC1), avoiding ADC2 which conflicts with ESP32 Wi-Fi.
- **Secrets isolated:** Credentials live only in gitignored `secrets.h`.
- **Fail-safe actuation:** Relay initializes OFF immediately at boot; max-runtime cap & sensor-fault cutoff prevent flooding.
