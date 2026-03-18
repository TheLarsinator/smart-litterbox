#ifndef HOMEASSISTANTSERVICE_H
#define HOMEASSISTANTSERVICE_H

#include <Arduino.h>
#include "MqttService.h"
#include "TimeService.h"

class HomeAssistantService {
private:
  MqttService* mqtt;
  TimeService* timeService;
  bool buildHomeAssistantTimestamp(char* buffer, size_t bufferSize, const char* errorMessage);
  
public:
  // MQTT Topics
  static constexpr const char* TOPIC_STATUS = "esp/smart-litterbox/status";
  static constexpr const char* TOPIC_WEIGHT = "esp/smart-litterbox/weight";
  static constexpr const char* TOPIC_CAT_ANALYSIS = "esp/smart-litterbox/cat_analysis";
  static constexpr const char* TOPIC_PRESENCE = "esp/smart-litterbox/presence";
  static constexpr const char* TOPIC_AIRQUALITY_MICS = "esp/smart-litterbox/airquality/mics5524";
  static constexpr const char* TOPIC_CALIBRATE = "esp/smart-litterbox/calibrate";
  static constexpr const char* TOPIC_TARE = "esp/smart-litterbox/tare";
  static constexpr const char* TOPIC_FILTER_ALPHA = "esp/smart-litterbox/filter_alpha";
  static constexpr const char* TOPIC_FILTER_ALPHA_STATE = "esp/smart-litterbox/filter_alpha/state";
  static constexpr const char* TOPIC_ANALYZER_STABILITY = "esp/smart-litterbox/analyzer/stability_threshold";
  static constexpr const char* TOPIC_ANALYZER_STABILITY_STATE = "esp/smart-litterbox/analyzer/stability_threshold/state";
  static constexpr const char* TOPIC_ANALYZER_SAMPLES = "esp/smart-litterbox/analyzer/stability_samples";
  static constexpr const char* TOPIC_ANALYZER_SAMPLES_STATE = "esp/smart-litterbox/analyzer/stability_samples/state";
  static constexpr const char* TOPIC_ANALYZER_SAMPLING_RATE = "esp/smart-litterbox/analyzer/sampling_rate";
  static constexpr const char* TOPIC_ANALYZER_SAMPLING_RATE_STATE = "esp/smart-litterbox/analyzer/sampling_rate/state";
  static constexpr const char* TOPIC_ANALYZER_MIN_WEIGHT = "esp/smart-litterbox/analyzer/min_weight_threshold";
  static constexpr const char* TOPIC_ANALYZER_MIN_WEIGHT_STATE = "esp/smart-litterbox/analyzer/min_weight_threshold/state";
  static constexpr const char* TOPIC_MOTION_TIMEOUT = "esp/smart-litterbox/motion_timeout";
  static constexpr const char* TOPIC_MOTION_TIMEOUT_STATE = "esp/smart-litterbox/motion_timeout/state";
  static constexpr const char* TOPIC_CLEANING_THRESHOLD = "esp/smart-litterbox/cleaning_threshold";
  static constexpr const char* TOPIC_CLEANING_THRESHOLD_STATE = "esp/smart-litterbox/cleaning_threshold/state";
  static constexpr const char* TOPIC_CLEANING_MODE_STATE = "esp/smart-litterbox/cleaning_mode/state";
  static constexpr const char* TOPIC_LAST_USE = "esp/smart-litterbox/last_use";
  static constexpr const char* TOPIC_LAST_CLEANED = "esp/smart-litterbox/last_cleaned";
  
  // Constructor
  HomeAssistantService(MqttService* mqttService, TimeService* timeService);
  
  // Home Assistant Discovery
  void publishDiscoveryMessages();
  
  // Air quality publishing
  void publishAirQualitySensor(const char* topic, 
                                float raw, float baseline, float delta);
  
  // Weight publishing
  void publishWeight(float weight);
  void publishCatAnalysis(float catWeight, float wasteWeight, float highestStableWeight);
  
  // Filter alpha publishing
  void publishFilterAlpha(float alpha);
  
  // Analyzer configuration publishing
  void publishStabilityThreshold(float threshold);
  void publishStabilitySamples(int samples);
  void publishSamplingRate(int hz);
  void publishMinWeightThreshold(float threshold);
  
  // Motion timeout publishing
  void publishMotionTimeout(int seconds);

  // Cleaning mode publishing
  void publishCleaningThreshold(float threshold);
  void publishCleaningMode(bool active);
  
  // Last use datetime publishing
  void publishLastUse();
  void publishLastCleaned();
  
  // Motion/presence publishing
  void publishMotionDetected(unsigned long timestamp);
  void publishMotionCleared();
  
  // Logging mode
  void publishLoggingMode(const char* mode);
};

#endif
