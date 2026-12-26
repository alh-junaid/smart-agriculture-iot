#pragma once

#include <Arduino.h>
#include <DHT.h>
#include "config.h"

struct SensorData {
  int soilRaw       = 0;
  int soilPct       = 0;
  bool soilFault    = false;
  float tempC       = NAN;
  float humidityPct = NAN;
  bool dhtValid     = false;
  bool rainDetected = false;
};

class SensorSuite {
public:
  SensorSuite() : _dht(PIN_DHT, DHT_TYPE) {}

  void begin() {
    pinMode(PIN_RAIN_DO, INPUT);
    analogReadResolution(12); // 0..4095
    _dht.begin();
  }

  SensorData read() {
    SensorData d;

    // Average multiple ADC1 reads to suppress noise
    long sum = 0;
    for (uint8_t i = 0; i < SOIL_SAMPLES; i++) {
      sum += analogRead(PIN_SOIL_ADC);
    }
    d.soilRaw = static_cast<int>(sum / SOIL_SAMPLES);

    // Fault detection: disconnected / shorted probe wire
    if (d.soilRaw <= SOIL_ADC_FAULT_LOW || d.soilRaw >= SOIL_ADC_FAULT_HIGH) {
      d.soilFault = true;
      d.soilPct = 0;
    } else {
      d.soilFault = false;
      int mapped = map(d.soilRaw, SOIL_ADC_DRY, SOIL_ADC_WET, 0, 100);
      d.soilPct = constrain(mapped, 0, 100);
    }

    // Rain sensor
    int rainPin = digitalRead(PIN_RAIN_DO);
    d.rainDetected = RAIN_ACTIVE_LOW ? (rainPin == LOW) : (rainPin == HIGH);

    // DHT temp & humidity
    float t = _dht.readTemperature();
    float h = _dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      d.tempC = t;
      d.humidityPct = h;
      d.dhtValid = true;
    } else {
      d.dhtValid = false;
    }

    return d;
  }

private:
  DHT _dht;
};
