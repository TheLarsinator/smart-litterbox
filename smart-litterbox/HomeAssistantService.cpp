#include "HomeAssistantService.h"

HomeAssistantService::HomeAssistantService(MqttService* mqttService, TimeService* timeServicePtr) {
  mqtt = mqttService;
  timeService = timeServicePtr;
}

bool HomeAssistantService::buildHomeAssistantTimestamp(char* buffer, size_t bufferSize, const char* errorMessage) {
  struct tm timeinfo;
  if (!timeService->getLocalTime(&timeinfo)) {
    Serial.println(errorMessage);
    return false;
  }

  // Format as ISO 8601 timestamp with timezone for Home Assistant.
  // Format before timezone colon fix: 2026-01-18T14:30:45+0100
  strftime(buffer, bufferSize, "%Y-%m-%dT%H:%M:%S%z", &timeinfo);

  // Insert colon in timezone offset (convert +0100 to +01:00).
  int len = strlen(buffer);
  if (len >= 2 && (size_t)(len + 1) < bufferSize) {
    buffer[len + 1] = '\0';
    buffer[len] = buffer[len - 1];
    buffer[len - 1] = buffer[len - 2];
    buffer[len - 2] = ':';
  }

  return true;
}

void HomeAssistantService::publishDiscoveryMessages() {
  // Device information (shared across all entities)
  String device = ",\"device\":{\"identifiers\":[\"smart_litterbox\"],\"name\":\"Smart Litter Box\",\"model\":\"ESP32-C6 w/ HX711, HW740 and MICS-5524\",\"manufacturer\":\"Lars van der Lee\"}";
  
  // MICS-5524 Raw Value Sensor
  String mics_raw_config = "{\"name\":\"MICS-5524 Raw\",\"unique_id\":\"smart_litterbox_mics_raw\",\"state_topic\":\"" + String(TOPIC_AIRQUALITY_MICS) + "\",\"value_template\":\"{{ value_json.raw }}\",\"unit_of_measurement\":\"ADC\",\"state_class\":\"measurement\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/mics_raw/config", mics_raw_config, true);
  
  // MICS-5524 Baseline Sensor
  String mics_baseline_config = "{\"name\":\"MICS-5524 Baseline\",\"unique_id\":\"smart_litterbox_mics_baseline\",\"state_topic\":\"" + String(TOPIC_AIRQUALITY_MICS) + "\",\"value_template\":\"{{ value_json.baseline }}\",\"unit_of_measurement\":\"ADC\",\"state_class\":\"measurement\",\"entity_category\":\"diagnostic\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/mics_baseline/config", mics_baseline_config, true);
  
  // MICS-5524 Delta Sensor
  String mics_delta_config = "{\"name\":\"MICS-5524 Delta\",\"unique_id\":\"smart_litterbox_mics_delta\",\"state_topic\":\"" + String(TOPIC_AIRQUALITY_MICS) + "\",\"value_template\":\"{{ value_json.delta }}\",\"unit_of_measurement\":\"ADC\",\"state_class\":\"measurement\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/mics_delta/config", mics_delta_config, true);
  
  // Presence Binary Sensor
  String presence_config = "{\"name\":\"Litter Box Presence\",\"unique_id\":\"smart_litterbox_presence\",\"state_topic\":\"" + String(TOPIC_PRESENCE) + "\",\"value_template\":\"{{ value_json.detected }}\",\"payload_on\":true,\"payload_off\":false,\"device_class\":\"motion\"" + device + "}";
  mqtt->publish("homeassistant/binary_sensor/smart_litterbox/presence/config", presence_config, true);
  
  // Weight Sensor
  String weight_config = "{\"name\":\"Litter Box Weight\",\"unique_id\":\"smart_litterbox_weight\",\"state_topic\":\"" + String(TOPIC_WEIGHT) + "\",\"value_template\":\"{{ value_json.weight }}\",\"unit_of_measurement\":\"g\",\"state_class\":\"measurement\",\"device_class\":\"weight\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/weight/config", weight_config, true);
  
  // Cat Weight Sensor
  String cat_weight_config = "{\"name\":\"Cat Weight\",\"unique_id\":\"smart_litterbox_cat_weight\",\"state_topic\":\"" + String(TOPIC_CAT_ANALYSIS) + "\",\"value_template\":\"{{ value_json.cat_weight }}\",\"unit_of_measurement\":\"g\",\"state_class\":\"measurement\",\"device_class\":\"weight\",\"icon\":\"mdi:cat\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/cat_weight/config", cat_weight_config, true);

  // Highest Stable Weight Sensor
  String highest_stable_weight_config = "{\"name\":\"Highest Stable Weight\",\"unique_id\":\"smart_litterbox_highest_stable_weight\",\"state_topic\":\"" + String(TOPIC_CAT_ANALYSIS) + "\",\"value_template\":\"{{ value_json.highest_stable_weight }}\",\"unit_of_measurement\":\"g\",\"state_class\":\"measurement\",\"device_class\":\"weight\",\"icon\":\"mdi:weight\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/highest_stable_weight/config", highest_stable_weight_config, true);
  
  // Waste Weight Sensor
  String waste_weight_config = "{\"name\":\"Waste Weight\",\"unique_id\":\"smart_litterbox_waste_weight\",\"state_topic\":\"" + String(TOPIC_CAT_ANALYSIS) + "\",\"value_template\":\"{{ value_json.waste_weight }}\",\"unit_of_measurement\":\"g\",\"state_class\":\"measurement\",\"device_class\":\"weight\",\"icon\":\"mdi:emoticon-poop\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/waste_weight/config", waste_weight_config, true);
  
  // Calibration Button
  String calibrate_config = "{\"name\":\"Calibrate Sensors\",\"unique_id\":\"smart_litterbox_calibrate\",\"command_topic\":\"" + String(TOPIC_CALIBRATE) + "\",\"payload_press\":\"CALIBRATE\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/button/smart_litterbox/calibrate/config", calibrate_config, true);
  
  // Tare Button
  String tare_config = "{\"name\":\"Tare Scale\",\"unique_id\":\"smart_litterbox_tare\",\"command_topic\":\"" + String(TOPIC_TARE) + "\",\"payload_press\":\"TARE\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/button/smart_litterbox/tare/config", tare_config, true);
  
  // Filter Alpha Number
  String filter_alpha_config = "{\"name\":\"Air Quality Filter Alpha\",\"unique_id\":\"smart_litterbox_filter_alpha\",\"command_topic\":\"" + String(TOPIC_FILTER_ALPHA) + "\",\"state_topic\":\"" + String(TOPIC_FILTER_ALPHA_STATE) + "\",\"min\":0.01,\"max\":1.0,\"step\":0.01,\"mode\":\"slider\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/filter_alpha/config", filter_alpha_config, true);
  
  // Stability Threshold Number
  String stability_config = "{\"name\":\"Analyzer Stability Threshold\",\"unique_id\":\"smart_litterbox_stability_threshold\",\"command_topic\":\"" + String(TOPIC_ANALYZER_STABILITY) + "\",\"state_topic\":\"" + String(TOPIC_ANALYZER_STABILITY_STATE) + "\",\"min\":5.0,\"max\":100.0,\"step\":5.0,\"unit_of_measurement\":\"g\",\"mode\":\"box\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/stability_threshold/config", stability_config, true);

  // Stability Samples Number
  String stability_samples_config = "{\"name\":\"Analyzer Stability Samples\",\"unique_id\":\"smart_litterbox_stability_samples\",\"command_topic\":\"" + String(TOPIC_ANALYZER_SAMPLES) + "\",\"state_topic\":\"" + String(TOPIC_ANALYZER_SAMPLES_STATE) + "\",\"min\":3,\"max\":20,\"step\":1,\"mode\":\"box\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/stability_samples/config", stability_samples_config, true);

  // Analysis Sampling Rate Number
  String sampling_rate_config = "{\"name\":\"Analyzer Sampling Rate\",\"unique_id\":\"smart_litterbox_sampling_rate\",\"command_topic\":\"" + String(TOPIC_ANALYZER_SAMPLING_RATE) + "\",\"state_topic\":\"" + String(TOPIC_ANALYZER_SAMPLING_RATE_STATE) + "\",\"min\":1,\"max\":10,\"step\":1,\"unit_of_measurement\":\"Hz\",\"mode\":\"slider\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/sampling_rate/config", sampling_rate_config, true);
  
  // Min Weight Threshold Number
  String min_weight_config = "{\"name\":\"Analyzer Min Weight\",\"unique_id\":\"smart_litterbox_min_weight_threshold\",\"command_topic\":\"" + String(TOPIC_ANALYZER_MIN_WEIGHT) + "\",\"state_topic\":\"" + String(TOPIC_ANALYZER_MIN_WEIGHT_STATE) + "\",\"min\":500.0,\"max\":5000.0,\"step\":100.0,\"unit_of_measurement\":\"g\",\"mode\":\"box\",\"entity_category\":\"config\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/min_weight_threshold/config", min_weight_config, true);
  
  // Motion Clear Timeout Number
  String motion_timeout_config = "{\"name\":\"Motion Clear Timeout\",\"unique_id\":\"smart_litterbox_motion_timeout\",\"command_topic\":\"" + String(TOPIC_MOTION_TIMEOUT) + "\",\"state_topic\":\"" + String(TOPIC_MOTION_TIMEOUT_STATE) + "\",\"min\":10,\"max\":300,\"step\":5,\"unit_of_measurement\":\"s\",\"mode\":\"slider\",\"entity_category\":\"config\",\"icon\":\"mdi:timer\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/motion_timeout/config", motion_timeout_config, true);

  // Cleaning Trigger Threshold Number
  String cleaning_threshold_config = "{\"name\":\"Cleaning Trigger Threshold\",\"unique_id\":\"smart_litterbox_cleaning_threshold\",\"command_topic\":\"" + String(TOPIC_CLEANING_THRESHOLD) + "\",\"state_topic\":\"" + String(TOPIC_CLEANING_THRESHOLD_STATE) + "\",\"min\":-5000,\"max\":0,\"step\":10,\"unit_of_measurement\":\"g\",\"mode\":\"box\",\"entity_category\":\"config\",\"icon\":\"mdi:scale-off\"" + device + "}";
  mqtt->publish("homeassistant/number/smart_litterbox/cleaning_threshold/config", cleaning_threshold_config, true);

  // Cleaning Mode Active Binary Sensor
  String cleaning_mode_config = "{\"name\":\"Cleaning Mode Active\",\"unique_id\":\"smart_litterbox_cleaning_mode\",\"state_topic\":\"" + String(TOPIC_CLEANING_MODE_STATE) + "\",\"payload_on\":\"ON\",\"payload_off\":\"OFF\",\"icon\":\"mdi:broom\"" + device + "}";
  mqtt->publish("homeassistant/binary_sensor/smart_litterbox/cleaning_mode/config", cleaning_mode_config, true);
  
  // Last Use Datetime Sensor
  String last_use_config = "{\"name\":\"Last Litter Box Use\",\"unique_id\":\"smart_litterbox_last_use\",\"state_topic\":\"" + String(TOPIC_LAST_USE) + "\",\"device_class\":\"timestamp\",\"icon\":\"mdi:clock-check\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/last_use/config", last_use_config, true);

  // Last Cleaned Datetime Sensor
  String last_cleaned_config = "{\"name\":\"Last Litter Box Cleaned\",\"unique_id\":\"smart_litterbox_last_cleaned\",\"state_topic\":\"" + String(TOPIC_LAST_CLEANED) + "\",\"device_class\":\"timestamp\",\"icon\":\"mdi:broom\"" + device + "}";
  mqtt->publish("homeassistant/sensor/smart_litterbox/last_cleaned/config", last_cleaned_config, true);
  
  Serial.println("Home Assistant discovery messages published");
}

void HomeAssistantService::publishAirQualitySensor(const char* topic,
                                                    float raw, float baseline, float delta) {
  // Create JSON message with sensor data
  String msg = "{\"raw\":" + String(raw, 2) + 
               ",\"baseline\":" + String(baseline, 2) + 
               ",\"delta\":" + String(delta, 2) + "}";
  
  mqtt->publish(topic, msg);
  
  // Log to serial
  Serial.print("Air quality - Raw: ");
  Serial.print(raw);
  Serial.print(" | Delta: ");
  Serial.print(delta);
  Serial.println();
}

void HomeAssistantService::publishWeight(float weight) {
  // Create JSON message with weight data
  String msg = "{\"weight\":" + String(weight, 2) + "}";
  
  mqtt->publish(TOPIC_WEIGHT, msg);
  
  // Log to serial
  Serial.print("Weight: ");
  Serial.print(weight);
  Serial.println(" g");
}

void HomeAssistantService::publishCatAnalysis(float catWeight, float wasteWeight, float highestStableWeight) {
  // Create JSON message with all analysis values
  String msg = "{\"cat_weight\":" + String(catWeight, 2) + ",\"waste_weight\":" + String(wasteWeight, 2) + ",\"highest_stable_weight\":" + String(highestStableWeight, 2) + "}";
  
  mqtt->publish(TOPIC_CAT_ANALYSIS, msg);
  
  // Log to serial
  Serial.print("Cat Analysis - Cat Weight: ");
  Serial.print(catWeight);
  Serial.print(" g | Waste Weight: ");
  Serial.print(wasteWeight);
  Serial.print(" g | Highest Stable Weight: ");
  Serial.print(highestStableWeight);
  Serial.println(" g");
}

void HomeAssistantService::publishFilterAlpha(float alpha) {
  String msg = String(alpha, 2);
  mqtt->publish(TOPIC_FILTER_ALPHA_STATE, msg);
}

void HomeAssistantService::publishStabilityThreshold(float threshold) {
  String msg = String(threshold, 1);
  mqtt->publish(TOPIC_ANALYZER_STABILITY_STATE, msg);
}

void HomeAssistantService::publishStabilitySamples(int samples) {
  String msg = String(samples);
  mqtt->publish(TOPIC_ANALYZER_SAMPLES_STATE, msg);
}

void HomeAssistantService::publishSamplingRate(int hz) {
  String msg = String(hz);
  mqtt->publish(TOPIC_ANALYZER_SAMPLING_RATE_STATE, msg);
}

void HomeAssistantService::publishMinWeightThreshold(float threshold) {
  String msg = String(threshold, 1);
  mqtt->publish(TOPIC_ANALYZER_MIN_WEIGHT_STATE, msg);
}

void HomeAssistantService::publishMotionTimeout(int seconds) {
  String msg = String(seconds);
  mqtt->publish(TOPIC_MOTION_TIMEOUT_STATE, msg);
}

void HomeAssistantService::publishCleaningThreshold(float threshold) {
  String msg = String(threshold, 1);
  mqtt->publish(TOPIC_CLEANING_THRESHOLD_STATE, msg);
}

void HomeAssistantService::publishCleaningMode(bool active) {
  mqtt->publish(TOPIC_CLEANING_MODE_STATE, active ? "ON" : "OFF");
}

void HomeAssistantService::publishMotionDetected(unsigned long timestamp) {
  String msg = "{\"detected\":true,\"timestamp\":" + String(timestamp) + "}";
  mqtt->publish(TOPIC_PRESENCE, msg);
}

void HomeAssistantService::publishMotionCleared() {
  String msg = "{\"detected\":false}";
  mqtt->publish(TOPIC_PRESENCE, msg);
}

void HomeAssistantService::publishLastUse() {
  char timestamp[35];
  if (!buildHomeAssistantTimestamp(timestamp, sizeof(timestamp), "Failed to obtain time for last use timestamp")) {
    return;
  }
  
  mqtt->publish(TOPIC_LAST_USE, timestamp, true);
  
  Serial.print("Last use updated: ");
  Serial.println(timestamp);
}

void HomeAssistantService::publishLastCleaned() {
  char timestamp[35];
  if (!buildHomeAssistantTimestamp(timestamp, sizeof(timestamp), "Failed to obtain time for last cleaned timestamp")) {
    return;
  }

  mqtt->publish(TOPIC_LAST_CLEANED, timestamp, true);

  Serial.print("Last cleaned updated: ");
  Serial.println(timestamp);
}

void HomeAssistantService::publishLoggingMode(const char* mode) {
  String msg = "logging_mode:";
  msg += mode;
  mqtt->publish(TOPIC_STATUS, msg);
}
