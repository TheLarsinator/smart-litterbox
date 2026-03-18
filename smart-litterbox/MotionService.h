#ifndef MOTIONSERVICE_H
#define MOTIONSERVICE_H

#include <Arduino.h>

class MotionService {
private:
  // Configuration
  int pirPin;
  unsigned long debounceTime;
  
  // State
  volatile bool motionTriggered;
  volatile unsigned long lastTriggerTime;
  
  // Static instance pointer for ISR
  static MotionService* instance;
  
  // Static ISR handler
  static void IRAM_ATTR staticISR();
  
  // Instance ISR handler
  void handleInterrupt();
  
public:
  // Constructor
  MotionService(int pinNum, unsigned long debounce = 2000);
  
  // Initialization
  void begin();
  
  // Check if motion was detected
  bool isTriggered();
  
  // Clear the triggered flag
  void clearTrigger();
  
  // Get last trigger time
  unsigned long getLastTriggerTime() { return lastTriggerTime; }
};

#endif
