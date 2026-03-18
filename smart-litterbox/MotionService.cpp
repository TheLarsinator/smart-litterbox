#include "MotionService.h"

// Initialize static instance pointer
MotionService* MotionService::instance = nullptr;

MotionService::MotionService(int pinNum, unsigned long debounce) {
  pirPin = pinNum;
  debounceTime = debounce;
  motionTriggered = false;
  lastTriggerTime = 0;
  
  // Set this as the instance for ISR
  instance = this;
}

void MotionService::begin() {
  pinMode(pirPin, INPUT);
  attachInterrupt(digitalPinToInterrupt(pirPin), staticISR, RISING);
  Serial.println("PIR sensor initialized with interrupt");
}

void IRAM_ATTR MotionService::staticISR() {
  if (instance != nullptr) {
    instance->handleInterrupt();
  }
}

void MotionService::handleInterrupt() {
  unsigned long now = millis();
  // Debounce check
  if (now - lastTriggerTime > debounceTime) {
    motionTriggered = true;
    lastTriggerTime = now;
  }
}

bool MotionService::isTriggered() {
  return motionTriggered;
}

void MotionService::clearTrigger() {
  motionTriggered = false;
}
