#ifndef MQTTSERVICE_H
#define MQTTSERVICE_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

class MqttService {
private:
  // WiFi credentials
  const char* wifiSsid;
  const char* wifiPassword;
  
  // MQTT settings
  const char* mqttBroker;
  int mqttPort;
  const char* mqttUser;
  const char* mqttPassword;
  const char* mqttClientId;
  
  // MQTT client
  WiFiClient espClient;
  PubSubClient mqttClient;
  
  // Connection management
  unsigned long lastReconnectAttempt;
  
  // Helper methods
  void setupWiFi();
  bool reconnectMQTT();
  
public:
  // Constructor
  MqttService(const char* ssid, const char* password, 
              const char* broker, int port,
              const char* user, const char* pass,
              const char* clientId);
  
  // Initialization
  void begin();
  
  // Connect and wait for connection (blocking)
  bool connectAndWait(int maxAttempts = 10);
  
  // Update method (call in loop)
  void update();
  
  // Publishing
  bool publish(const char* topic, const char* message, bool retained = false);
  bool publish(const char* topic, String message, bool retained = false);
  
  // Subscribing
  bool subscribe(const char* topic);
  
  // Status check
  bool isConnected();
  
  // Set callback for incoming messages
  void setCallback(MQTT_CALLBACK_SIGNATURE);
};

#endif
