#include "AirQualityService.h"

AirQualityService::AirQualityService(int pinNum, int samples, unsigned long warmupTime, float alpha) {
  sensorPin = pinNum;
  gasSamples = samples;
  gasWarmupTime = warmupTime;
  filterAlpha = constrain(alpha, 0.0, 1.0);  // Ensure alpha is between 0 and 1
  
  baseline = 0;
  sensorWarmedUp = false;
  sensorStartTime = 0;
  filteredValue = 0;
  filterInitialized = false;
}

void AirQualityService::begin() {
  pinMode(sensorPin, INPUT);
  analogReadResolution(12);  // 12-bit ADC resolution (0-4095)
  
  sensorStartTime = millis();
  Serial.println("Air quality sensor warming up... (3 minutes)");
}

bool AirQualityService::isReady() {
  // Check sensor warmup status
  if (!sensorWarmedUp && (millis() - sensorStartTime >= gasWarmupTime)) {
    sensorWarmedUp = true;
    baseline = readSensor();
    Serial.println("Air quality sensor warmup complete!");
    Serial.print("Air quality baseline: ");
    Serial.println(baseline);
  }
  
  return sensorWarmedUp;
}

float AirQualityService::getAirQuality() {
  return readSensor();
}

float AirQualityService::readSensor() {
  long sum = 0;
  for (int i = 0; i < gasSamples; i++) {
    sum += analogRead(sensorPin);
    delay(10);
  }
  float average = sum / (float)gasSamples;
  
  // Apply exponential moving average (EMA) lowpass filter
  if (!filterInitialized) {
    filteredValue = average;
    filterInitialized = true;
  } else {
    filteredValue = (filterAlpha * average) + ((1.0 - filterAlpha) * filteredValue);
  }
  
  // Convert to voltage (assuming 3.3V reference)
  // float voltage = (average / 4095.0) * 3.3;
  
  return filteredValue;  // Return filtered ADC value
}

float AirQualityService::getDelta() {
  if (!sensorWarmedUp) return 0;
  return getAirQuality() - baseline;
}

void AirQualityService::calibrate() {
  Serial.println("Calibrating air quality sensor...");
  delay(2000);  // Wait for air to stabilize
  
  filterInitialized = false;  // Reset filter
  baseline = readSensor();
  Serial.print("Air quality new baseline: ");
  Serial.println(baseline);
}

void AirQualityService::setFilterAlpha(float alpha) {
  filterAlpha = constrain(alpha, 0.0, 1.0);
  Serial.print("Air quality filter alpha set to: ");
  Serial.println(filterAlpha);
}
