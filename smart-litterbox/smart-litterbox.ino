#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"
#include "AirQualityService.h"
#include "MotionService.h"
#include "WeightService.h"
#include "MqttService.h"
#include "HomeAssistantService.h"
#include "CatAnalyzerService.h"
#include "OtaService.h"
#include "TimeService.h"

// WiFi credentials
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

// MQTT Broker settings
const char* mqtt_broker = MQTT_BROKER;
const int mqtt_port = MQTT_PORT;
const char* mqtt_user = MQTT_USER;
const char* mqtt_password = MQTT_PASSWORD;
const char* mqtt_client_id = MQTT_CLIENT_ID;

// OTA settings
const char* ota_hostname = OTA_HOSTNAME;
const char* ota_password = OTA_PASSWORD;

// Time settings
const long gmt_offset_sec = 3600;
const int daylight_offset_sec = 3600;
const char* ntp_server_1 = "pool.ntp.org";
const char* ntp_server_2 = "time.nist.gov";

// MICS-5524 Gas Sensor Configuration
const int MICS_SENSOR_PIN = A1;  // Analog pin for MICS-5524
const int GAS_SAMPLES = 10;      // Number of samples for averaging
const int GAS_WARMUP_TIME = 180000;  // 3 minutes warmup time in milliseconds

// PIR Sensor Configuration (HW740)
const int PIR_SENSOR_PIN = 2;     // Digital pin for PIR sensor (interrupt capable)
const unsigned long PIR_DEBOUNCE = 2000;  // 2 seconds debounce

// HX711 Weight Sensor Configuration
const int HX711_DOUT_PIN = 20;    // Data pin for HX711
const int HX711_SCK_PIN = 19;      // Clock pin for HX711
const float HX711_CALIBRATION = 27.96; // 29.468;  // Calibration factor (adjust for your scale)

// Logging Configuration
const unsigned long PUBLISH_INTERVAL = 60000;  // 1 minute
unsigned long motionClearTimeout = 60000;  // 1 minute (configurable)
const int ANALYZER_STABILITY_SAMPLES = 5;  // Number of samples needed for stable cat weight
int analyzerSamplingRateHz = 2;  // Analysis sampling rate in Hz
unsigned long analysisModeInterval = 500;  // Milliseconds between measurements
float cleaningTriggerThreshold = -2000.0;  // Trigger cleaning mode at or below this weight (g)

unsigned long lastMotionTime = 0;
bool motionCleared = true;  // Start with cleared state
bool analysisMode = false;
bool cleaningModeActive = false;
unsigned long lastAnalysisMeasurement = 0;
unsigned long lastCleaningAirMeasurement = 0;

// Air Quality Services
AirQualityService micsSensor(MICS_SENSOR_PIN, GAS_SAMPLES, GAS_WARMUP_TIME);

// Motion Service
MotionService motionSensor(PIR_SENSOR_PIN, PIR_DEBOUNCE);

// Weight Service
WeightService weightSensor(HX711_DOUT_PIN, HX711_SCK_PIN, HX711_CALIBRATION);

// MQTT Service
MqttService mqtt(ssid, password, mqtt_broker, mqtt_port, mqtt_user, mqtt_password, mqtt_client_id);

// Time Service
TimeService timeService(gmt_offset_sec, daylight_offset_sec, ntp_server_1, ntp_server_2);

// Home Assistant Service
HomeAssistantService homeAssistant(&mqtt, &timeService);

// Cat Analyzer Service
CatAnalyzerService catAnalyzer;

// OTA Service
OtaService ota(ota_hostname, ota_password);


unsigned long lastReconnectAttempt = 0;
unsigned long lastPublish = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);  // Wait for serial to be ready
  Serial.println("Smart Litterbox starting...");
  
  // Initialize air quality sensors
  micsSensor.begin();
  
  // Initialize motion sensor
  motionSensor.begin();
  
  // Initialize weight sensor
  weightSensor.begin();
  
  // Initialize MQTT service
  mqtt.begin();
  mqtt.setCallback(mqttCallback);

  // Configure cat analyzer
  catAnalyzer.setStabilitySamples(ANALYZER_STABILITY_SAMPLES);
  
  timeService.begin();
  
  ota.begin();
  
  // Wait for MQTT connection before publishing discovery
  if (mqtt.connectAndWait()) {
    homeAssistant.publishDiscoveryMessages();
    
    // Subscribe to calibration command topic
    mqtt.subscribe(HomeAssistantService::TOPIC_CALIBRATE);
    
    // Subscribe to tare command topic
    mqtt.subscribe(HomeAssistantService::TOPIC_TARE);
    
    // Subscribe to filter alpha command topic
    mqtt.subscribe(HomeAssistantService::TOPIC_FILTER_ALPHA);
    
    // Subscribe to analyzer configuration topics
    mqtt.subscribe(HomeAssistantService::TOPIC_ANALYZER_STABILITY);
    mqtt.subscribe(HomeAssistantService::TOPIC_ANALYZER_SAMPLES);
    mqtt.subscribe(HomeAssistantService::TOPIC_ANALYZER_SAMPLING_RATE);
    mqtt.subscribe(HomeAssistantService::TOPIC_ANALYZER_MIN_WEIGHT);
    
    // Subscribe to motion timeout topic
    mqtt.subscribe(HomeAssistantService::TOPIC_MOTION_TIMEOUT);

    // Subscribe to cleaning mode configuration topics
    mqtt.subscribe(HomeAssistantService::TOPIC_CLEANING_THRESHOLD);
    
    // Wait for Home Assistant to process discovery messages
    delay(500);
    
    // Publish initial filter alpha value
    homeAssistant.publishFilterAlpha(micsSensor.getFilterAlpha());
    
    // Publish initial analyzer configuration values
    homeAssistant.publishStabilityThreshold(catAnalyzer.getStabilityThreshold());
    homeAssistant.publishStabilitySamples(catAnalyzer.getStabilitySamples());
    homeAssistant.publishSamplingRate(analyzerSamplingRateHz);
    homeAssistant.publishMinWeightThreshold(catAnalyzer.getMinWeightThreshold());
    
    // Publish initial motion timeout value (convert ms to seconds)
    homeAssistant.publishMotionTimeout(motionClearTimeout / 1000);

    // Publish initial cleaning mode configuration and state
    homeAssistant.publishCleaningThreshold(cleaningTriggerThreshold);
    homeAssistant.publishCleaningMode(cleaningModeActive);
  } else {
    Serial.println("Failed to connect to MQTT broker. Discovery messages not sent.");
  }
  
  Serial.println("Setup complete!");
}

void loop() {
  // Handle OTA updates
  ota.update();
  
  // Maintain MQTT connection
  mqtt.update();
  
  // Handle motion detection
  if (motionSensor.isTriggered()) {
    motionSensor.clearTrigger();
    handleMotionDetection();
  }

  // Check if motion should be cleared (configurable timeout)
  if (!motionCleared && (millis() - lastMotionTime >= motionClearTimeout)) {
    motionCleared = true;
    homeAssistant.publishMotionCleared();
    Serial.println("Motion cleared - no detection for timeout period");

    if (analysisMode) {
      analysisMode = false;
      // Power off the scale
      weightSensor.powerOff();
      
      // Get and publish analysis results.
      CatAnalysisResult result = catAnalyzer.GetResult();
      if (result.isValid) {
        Serial.println("Analysis complete - publishing results");
        homeAssistant.publishCatAnalysis(result.catWeight, result.wasteWeight, result.highestStableWeight);
        homeAssistant.publishLastUse();
      }
      
      // Tare the scale after analysis
      weightSensor.tare();
      Serial.println("Scale tared after analysis");
      
      catAnalyzer.Reset();
    } else if (cleaningModeActive) {
      cleaningModeActive = false;
      homeAssistant.publishCleaningMode(cleaningModeActive);
      homeAssistant.publishLastCleaned();
      weightSensor.tare();
      Serial.println("Cleaning mode ended - no detection for timeout period");
    }
  }
  
  // Analysis mode: measure weight at 2 Hz
  if (analysisMode && (millis() - lastAnalysisMeasurement >= analysisModeInterval)) {
    lastAnalysisMeasurement = millis();
    if (weightSensor.isScaleReady()) {
      float weight = weightSensor.getWeight();  // Fast read without power cycling

      // Abort analysis and enter cleaning mode when threshold is breached.
      if (weight <= cleaningTriggerThreshold) {
        analysisMode = false;
        cleaningModeActive = true;
        homeAssistant.publishCleaningMode(cleaningModeActive);
        weightSensor.powerOff();
        catAnalyzer.Reset();
        Serial.print("Cleaning mode started - weight threshold breached: ");
        Serial.print(weight);
        Serial.println(" g");
        return;
      }

      catAnalyzer.AnalyzeWeight(weight);
      homeAssistant.publishWeight(weight);
    }
    
    if (micsSensor.isReady()) {
      homeAssistant.publishAirQualitySensor(
        HomeAssistantService::TOPIC_AIRQUALITY_MICS,
        micsSensor.getAirQuality(),
        micsSensor.getBaseline(),
        micsSensor.getDelta()
      );
    }
  }
  
  // Cleaning mode: sample air quality at 2 Hz
  if (cleaningModeActive && (millis() - lastCleaningAirMeasurement >= 500UL)) {
    lastCleaningAirMeasurement = millis();
    if (micsSensor.isReady()) {
      homeAssistant.publishAirQualitySensor(
        HomeAssistantService::TOPIC_AIRQUALITY_MICS,
        micsSensor.getAirQuality(),
        micsSensor.getBaseline(),
        micsSensor.getDelta()
      );
    }
  }

  // Publish sensor data periodically (skip during analysis mode)
  if (!analysisMode && !cleaningModeActive) {
    unsigned long now = millis();
    if (now - lastPublish > PUBLISH_INTERVAL) {
      lastPublish = now;
      publishSensorData();
      weightSensor.tare();
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("]: ");
  
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);
  
  // Handle calibration command
  if (String(topic) == HomeAssistantService::TOPIC_CALIBRATE) {
    if (message == "CALIBRATE") {
      Serial.println("Calibration command received!");
      micsSensor.calibrate();
      publishSensorData();
    }
  }
  
  // Handle tare command
  if (String(topic) == HomeAssistantService::TOPIC_TARE) {
    if (message == "TARE") {
      Serial.println("Tare command received!");
      weightSensor.tare();
      publishSensorData();
    }
  }
  
  // Handle filter alpha command
  if (String(topic) == HomeAssistantService::TOPIC_FILTER_ALPHA) {
    float alpha = message.toFloat();
    if (alpha >= 0.01 && alpha <= 1.0) {
      micsSensor.setFilterAlpha(alpha);
      homeAssistant.publishFilterAlpha(alpha);
    } else {
      Serial.println("Invalid alpha value received");
    }
  }
  
  // Handle stability threshold command
  if (String(topic) == HomeAssistantService::TOPIC_ANALYZER_STABILITY) {
    if (analysisMode) {
      Serial.println("Cannot change stability threshold during analysis session");
      return;
    }
    float threshold = message.toFloat();
    if (threshold >= 5.0 && threshold <= 100.0) {
      catAnalyzer.setStabilityThreshold(threshold);
      homeAssistant.publishStabilityThreshold(threshold);
      Serial.print("Stability threshold set to: ");
      Serial.println(threshold);
    } else {
      Serial.println("Invalid stability threshold received");
    }
  }
  
  // Handle min weight threshold command
  if (String(topic) == HomeAssistantService::TOPIC_ANALYZER_MIN_WEIGHT) {
    if (analysisMode) {
      Serial.println("Cannot change min weight threshold during analysis session");
      return;
    }
    float threshold = message.toFloat();
    if (threshold >= 500.0 && threshold <= 5000.0) {
      catAnalyzer.setMinWeightThreshold(threshold);
      homeAssistant.publishMinWeightThreshold(threshold);
      Serial.print("Min weight threshold set to: ");
      Serial.println(threshold);
    } else {
      Serial.println("Invalid min weight threshold received");
    }
  }

  // Handle stability samples command
  if (String(topic) == HomeAssistantService::TOPIC_ANALYZER_SAMPLES) {
    if (analysisMode) {
      Serial.println("Cannot change stability samples during analysis session");
      return;
    }
    int samples = message.toInt();
    if (samples >= 3 && samples <= 20) {
      catAnalyzer.setStabilitySamples(samples);
      homeAssistant.publishStabilitySamples(catAnalyzer.getStabilitySamples());
      Serial.print("Stability samples set to: ");
      Serial.println(catAnalyzer.getStabilitySamples());
    } else {
      Serial.println("Invalid stability samples received (must be 3-20)");
    }
  }

  // Handle analysis sampling rate command
  if (String(topic) == HomeAssistantService::TOPIC_ANALYZER_SAMPLING_RATE) {
    if (analysisMode) {
      Serial.println("Cannot change sampling rate during analysis session");
      return;
    }
    int hz = message.toInt();
    if (hz >= 1 && hz <= 10) {
      analyzerSamplingRateHz = hz;
      analysisModeInterval = 1000UL / analyzerSamplingRateHz;
      homeAssistant.publishSamplingRate(analyzerSamplingRateHz);
      Serial.print("Analysis sampling rate set to: ");
      Serial.print(analyzerSamplingRateHz);
      Serial.println(" Hz");
    } else {
      Serial.println("Invalid sampling rate received (must be 1-10 Hz)");
    }
  }
  
  // Handle motion clear timeout command
  if (String(topic) == HomeAssistantService::TOPIC_MOTION_TIMEOUT) {
    if (analysisMode) {
      Serial.println("Cannot change motion timeout during analysis session");
      return;
    }
    int seconds = message.toInt();
    if (seconds >= 10 && seconds <= 300) {
      motionClearTimeout = seconds * 1000;  // Convert seconds to milliseconds
      homeAssistant.publishMotionTimeout(seconds);
      Serial.print("Motion clear timeout set to: ");
      Serial.print(seconds);
      Serial.println(" seconds");
    } else {
      Serial.println("Invalid motion timeout received (must be 10-300 seconds)");
    }
  }

  // Handle cleaning trigger threshold command
  if (String(topic) == HomeAssistantService::TOPIC_CLEANING_THRESHOLD) {
    float threshold = message.toFloat();
    if (threshold >= -2000.0 && threshold <= 0.0) {
      cleaningTriggerThreshold = threshold;
      homeAssistant.publishCleaningThreshold(threshold);
      Serial.print("Cleaning trigger threshold set to: ");
      Serial.print(threshold);
      Serial.println(" g");
    } else {
      Serial.println("Invalid cleaning trigger threshold received (must be -2000 to 0 g)");
    }
  }
}

// Handle motion detection event
void handleMotionDetection() {
  Serial.println("\n===== MOTION DETECTED! =====");

  if (motionCleared)
  {
    // Publish presence detection to Home Assistant
    homeAssistant.publishMotionDetected(millis());

    if (cleaningModeActive) {
      Serial.println("Cleaning mode active - analysis start skipped");
      lastMotionTime = millis();
      motionCleared = false;
      return;
    }

    // First motion after clear - start analysis mode
    analysisMode = true;
    lastAnalysisMeasurement = 0;  // Force immediate measurement
    catAnalyzer.Reset();
    
    // Power on the scale for continuous measurements
    weightSensor.powerOn();
    delay(100);  // Allow scale to stabilize
    
    Serial.println("Analysis mode started - measuring weight at 2 Hz");
  }

  // Update motion tracking
  lastMotionTime = millis();
  motionCleared = false;
}

void publishSensorData() {
  if (mqtt.isConnected()) {
    // Read and publish MICS-5524 sensor data if warmed up
    if (micsSensor.isReady()) {
      homeAssistant.publishAirQualitySensor(
        HomeAssistantService::TOPIC_AIRQUALITY_MICS,
        micsSensor.getAirQuality(),
        micsSensor.getBaseline(),
        micsSensor.getDelta()
      );
    } else {
      Serial.println("MICS-5524 sensor still warming up...");
    }
    
    // Read and publish weight sensor data if ready
    if (weightSensor.isScaleReady()) {
      homeAssistant.publishWeight(weightSensor.getWeightWithPowerUpAndDown());
    } else {
      Serial.println("Weight sensor not ready...");
    }
  }
}
