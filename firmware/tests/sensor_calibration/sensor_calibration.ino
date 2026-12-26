/*
 * Bench Verification & Sensor Calibration Sketch
 * Project: Smart Agriculture Solutions (ESP32)
 *
 * Run this FIRST before connecting the pump to live irrigation!
 * Serial Monitor: 115200 baud
 *
 * Serial commands:
 *   1 -> Relay ON  (test click / polarity)
 *   0 -> Relay OFF
 */

#include <Arduino.h>
#include <DHT.h>

// Match pins in ../smart_agri_esp32/config.h (ALL on the same left side!)
constexpr uint8_t PIN_SOIL_ADC   = 32;  // ADC1_CH4 (safe with Wi-Fi)
constexpr uint8_t PIN_DHT        = 33;  // DHT11 DATA
constexpr uint8_t PIN_RAIN_DO    = 34;  // Rain sensor DO (input-only; module has pull-up)
constexpr uint8_t PIN_RELAY      = 26;  // Clean boot, no strapping conflict

#define DHT_TYPE DHT11                  // Change to DHT22 if white housing
constexpr bool RELAY_ACTIVE_LOW = true; // 5V Active-LOW relay (High-Z INPUT for clean OFF)
constexpr bool RAIN_ACTIVE_LOW  = true; // Most LM393 rain modules output LOW on rain

DHT dht(PIN_DHT, DHT_TYPE);
unsigned long lastPrintMs = 0;

void setRelay(bool on) {
  if (RELAY_ACTIVE_LOW) {
    if (on) {
      pinMode(PIN_RELAY, OUTPUT);
      digitalWrite(PIN_RELAY, LOW);
    } else {
      pinMode(PIN_RELAY, INPUT); // High-Z prevents 5V->3.3V leakage keeping relay stuck ON
    }
  } else {
    pinMode(PIN_RELAY, OUTPUT);
    digitalWrite(PIN_RELAY, on ? HIGH : LOW);
  }
  Serial.printf("[RELAY] -> %s\n", on ? "ON" : "OFF");
}

int readSoilAveraged(uint8_t samples = 20) {
  long sum = 0;
  for (uint8_t i = 0; i < samples; i++) {
    sum += analogRead(PIN_SOIL_ADC);
    delay(5);
  }
  return static_cast<int>(sum / samples);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // Initialize relay safely OFF first
  pinMode(PIN_RELAY, OUTPUT);
  setRelay(false);

  pinMode(PIN_RAIN_DO, INPUT);
  analogReadResolution(12); // 0..4095

  dht.begin();

  Serial.println("\n=== Smart Agriculture Calibration Tool ===");
  Serial.println("1) Hold soil probe in DRY air/soil -> note SOIL_ADC_DRY");
  Serial.println("2) Place probe tip in WET soil     -> note SOIL_ADC_WET");
  Serial.println("3) Send '1' (Relay ON) or '0' (Relay OFF) to test relay");
  Serial.println("==========================================\n");
}

void loop() {
  // Handle manual relay toggle via Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '1') setRelay(true);
    else if (c == '0') setRelay(false);
  }

  if (millis() - lastPrintMs >= 1500) {
    lastPrintMs = millis();

    int soilRaw = readSoilAveraged(20);
    bool rainRaw = digitalRead(PIN_RAIN_DO);
    bool rainDetected = RAIN_ACTIVE_LOW ? (rainRaw == LOW) : (rainRaw == HIGH);

    float tempC = dht.readTemperature();
    float humPct = dht.readHumidity();

    Serial.printf("Soil Raw: %4d | Rain: %s (DO=%d) | ",
                  soilRaw, rainDetected ? "YES" : "NO ", rainRaw);

    if (isnan(tempC) || isnan(humPct)) {
      Serial.println("DHT: READ FAILED (check wiring / DHT_TYPE)");
    } else {
      Serial.printf("Temp: %.1f C | Hum: %.1f %%\n", tempC, humPct);
    }
  }
}
