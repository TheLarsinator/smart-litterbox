#ifndef WEIGHTSERVICE_H
#define WEIGHTSERVICE_H

#include <Arduino.h>
#include <HX711.h>

class WeightService {
private:
  HX711 scale;
  int dataPin;
  int clockPin;
  float calibrationFactor;
  float currentWeight;
  bool isReady;
  
public:
  // Constructor
  WeightService(int dout, int sck, float calibration);
  
  // Initialization
  void begin();
  
  // Getters
  float getWeight();  // Read weight without power control
  float getWeightWithPowerUpAndDown();  // Read weight with power up/down
  bool isScaleReady() { return isReady; }
  
  // Power control
  void powerOn();
  void powerOff();
  
  // Tare function
  void tare();
};

#endif
