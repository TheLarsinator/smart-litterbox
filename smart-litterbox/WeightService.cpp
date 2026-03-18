#include "WeightService.h"

WeightService::WeightService(int dout, int sck, float calibration) {
  dataPin = dout;
  clockPin = sck;
  calibrationFactor = calibration;
  currentWeight = 0.0;
  isReady = false;
}

void WeightService::begin() {
  Serial.println("Initializing HX711 weight sensor...");
  
  scale.begin(dataPin, clockPin);

  const int maxAttempts = 3;
  bool found = false;

  // Retry startup a fixed number of times in case the HX711 is slow to respond.
  for (int attempt = 1; attempt <= maxAttempts; attempt++) {
    if (scale.wait_ready_timeout(1000)) {
      found = true;
      break;
    }

    Serial.print("HX711 not ready on attempt ");
    Serial.print(attempt);
    Serial.print(" of ");
    Serial.println(maxAttempts);

    if (attempt < maxAttempts) {
      delay(500);
    }
  }

  // Check if HX711 is connected
  if (found) {
    Serial.println("HX711 found and ready");
    
    // Set the calibration factor
    scale.set_scale(calibrationFactor);
    
    // Tare the scale to zero
    scale.tare();
    
    // Power down to prevent drift
    scale.power_down();
    
    isReady = true;
    Serial.println("Weight sensor initialized, tared, and powered down");
  } else {
    Serial.println("HX711 not found. Check wiring.");
    isReady = false;
  }
}

float WeightService::getWeight() {
  if (!isReady) {
    Serial.println("Cannot read weight: scale not ready");
    return 0.0;
  }
  
  // Read weight without power control (assumes scale is already powered on)
  if (scale.wait_ready_timeout(500)) {
    currentWeight = scale.get_units(10);  // Average of 10 readings
    Serial.print("Weight reading: ");
    Serial.println(currentWeight);
  } else {
    Serial.println("HX711 timeout - sensor not ready for reading");
    currentWeight = 0.0;
  }
  
  return currentWeight;
}

float WeightService::getWeightWithPowerUpAndDown() {
  if (!isReady) {
    Serial.println("Cannot read weight: scale not ready");
    return 0.0;
  }
  
  // Power up the HX711
  scale.power_up();
  
  // Wait for the sensor to stabilize after power up
  delay(100);
  
  // Check if scale is ready before reading
  if (scale.wait_ready_timeout(500)) {
    currentWeight = scale.get_units(10);  // Average of 10 readings
    Serial.print("Weight reading: ");
    Serial.println(currentWeight);
  } else {
    Serial.println("HX711 timeout - sensor not ready for reading");
    currentWeight = 0.0;
  }
  
  // Power down to prevent drift
  scale.power_down();
  
  return currentWeight;
}

void WeightService::powerOn() {
  if (!isReady) {
    Serial.println("Cannot power on: scale not ready");
    return;
  }
  
  scale.power_up();
  Serial.println("Scale powered on");
}

void WeightService::powerOff() {
  if (!isReady) {
    Serial.println("Cannot power off: scale not ready");
    return;
  }
  
  scale.power_down();
  Serial.println("Scale powered off");
}

void WeightService::tare() {
  if (!isReady) {
    Serial.println("Cannot tare: scale not ready");
    return;
  }
  
  Serial.println("Taring scale...");
  
  // Power up before taring
  scale.power_up();
  delay(100);
  
  scale.tare();
  currentWeight = 0.0;
  
  // Power down after taring
  scale.power_down();
  
  Serial.println("Scale tared successfully");
}
