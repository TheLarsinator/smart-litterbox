#include "MqttService.h"

MqttService::MqttService(const char* ssid, const char* password,
                         const char* broker, int port,
                         const char* user, const char* pass,
                         const char* clientId)
  : mqttClient(espClient) {
  wifiSsid = ssid;
  wifiPassword = password;
  mqttBroker = broker;
  mqttPort = port;
  mqttUser = user;
  mqttPassword = pass;
  mqttClientId = clientId;
  lastReconnectAttempt = 0;
}

void MqttService::begin() {
  setupWiFi();
  mqttClient.setBufferSize(2048);  // Increase buffer size for Home Assistant discovery messages
  mqttClient.setServer(mqttBroker, mqttPort);
}

bool MqttService::connectAndWait(int maxAttempts) {
  int attempts = 0;
  while (!mqttClient.connected() && attempts < maxAttempts) {
    if (reconnectMQTT()) {
      return true;
    }
    attempts++;
    delay(1000);
  }
  return mqttClient.connected();
}

void MqttService::setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(wifiSsid);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid, wifiPassword);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
  }
}

bool MqttService::reconnectMQTT() {
  Serial.print("Attempting MQTT connection...");
  
  if (mqttClient.connect(mqttClientId, mqttUser, mqttPassword)) {
    Serial.println("connected!");
    // Publish online status
    mqttClient.publish("esp/smart-litterbox/status", "online", true);
    // Note: Subscriptions should be done after connection
    return true;
  } else {
    Serial.print("failed, rc=");
    Serial.print(mqttClient.state());
    Serial.println(" retrying in 5 seconds");
    return false;
  }
}

void MqttService::update() {
  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > 5000) {
      lastReconnectAttempt = now;
      if (reconnectMQTT()) {
        lastReconnectAttempt = 0;
      }
    }
  } else {
    mqttClient.loop();
  }
}

bool MqttService::publish(const char* topic, const char* message, bool retained) {
  if (mqttClient.connected()) {
    bool success = mqttClient.publish(topic, message, retained);
    if (success) {
      Serial.print("Published to ");
      Serial.print(topic);
      Serial.print(": ");
      Serial.println(message);
    }
    return success;
  }
  return false;
}

bool MqttService::publish(const char* topic, String message, bool retained) {
  return publish(topic, message.c_str(), retained);
}

bool MqttService::subscribe(const char* topic) {
  if (mqttClient.connected()) {
    bool success = mqttClient.subscribe(topic);
    if (success) {
      Serial.print("Subscribed to: ");
      Serial.println(topic);
    }
    return success;
  }
  return false;
}

bool MqttService::isConnected() {
  return mqttClient.connected();
}

void MqttService::setCallback(MQTT_CALLBACK_SIGNATURE) {
  mqttClient.setCallback(callback);
}
