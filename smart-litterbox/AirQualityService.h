#ifndef AIRQUALITYSERVICE_H
#define AIRQUALITYSERVICE_H

#include <Arduino.h>

class AirQualityService {
private:
  // Sensor Configuration
  int sensorPin;
  int gasSamples;
  unsigned long gasWarmupTime;
  
  // Sensor State
  float baseline;
  bool sensorWarmedUp;
  unsigned long sensorStartTime;
  
  // Lowpass filter state
  float filteredValue;
  bool filterInitialized;
  float filterAlpha;  // Smoothing factor (0-1, lower = more smoothing)
  
  // Helper methods
  float readSensor();
  
public:
  // Constructor
  AirQualityService(int pinNum, int samples = 10, unsigned long warmupTime = 180000, float alpha = 0.25);
  
  // Initialization
  void begin();
  
  // Getters for sensor data
  float getAirQuality();
  float getBaseline() { return baseline; }
  float getDelta();
  float getFilterAlpha() { return filterAlpha; }
  
  // Setters
  void setFilterAlpha(float alpha);
  
  // Status checks
  bool isReady();
  
  // Calibration
  void calibrate();
};

#endif
