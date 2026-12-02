#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>

#if __has_include("config.h")
#include "config.h"
#else
#include "config.example.h"
#endif

struct ArcadeButton {
  const char *code;
  uint8_t pin;
  bool lastRawState;
  bool stableState;
  unsigned long lastDebounceTime;
};

static ArcadeButton BUTTONS[] = {
    {"RED", PIN_BTN_RED, HIGH, HIGH, 0},
    {"BLUE", PIN_BTN_BLUE, HIGH, HIGH, 0},
    {"YELLOW", PIN_BTN_YELLOW, HIGH, HIGH, 0},
    {"GREEN", PIN_BTN_GREEN, HIGH, HIGH, 0},
};

static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);
static String buttonTopic;
static String statusTopic;
static unsigned long lastHeartbeatMs = 0;

static void blinkCelebration() {
  for (int i = 0; i < 6; i++) {
    digitalWrite(PIN_STATUS_LED, i % 2 == 0 ? LOW : HIGH);
    delay(90);
  }
  digitalWrite(PIN_STATUS_LED, HIGH);
}

static void onMqttMessage(char *topic, byte *payload, unsigned int length) {
  (void)payload;
  (void)length;
  String topicStr(topic);
  if (topicStr.endsWith("/completed")) {
    Serial.printf("[session] completed event on %s\n", topic);
    blinkCelebration();
  }
}

static void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(PIN_STATUS_LED, !digitalRead(PIN_STATUS_LED));
    delay(250);
  }

  digitalWrite(PIN_STATUS_LED, HIGH);
  Serial.printf("[wifi] connected: %s\n", WiFi.localIP().toString().c_str());
}

static void publishHeartbeat() {
  if (!mqttClient.connected()) {
    return;
  }

  JsonDocument doc;
  doc["deviceId"] = MAMORU_DEVICE_ID;
  doc["online"] = true;
  doc["rssi"] = WiFi.RSSI();
  doc["uptimeMs"] = millis();

  char payload[160];
  serializeJson(doc, payload, sizeof(payload));
  mqttClient.publish(statusTopic.c_str(), payload, true);
}

static void connectMqtt() {
  while (!mqttClient.connected()) {
    String clientId = String("mamoru-esp32-") + MAMORU_DEVICE_ID;

    JsonDocument lwtDoc;
    lwtDoc["deviceId"] = MAMORU_DEVICE_ID;
    lwtDoc["online"] = false;
    char lwtPayload[96];
    serializeJson(lwtDoc, lwtPayload, sizeof(lwtPayload));

    bool connected = false;
    if (strlen(MQTT_USERNAME) > 0) {
      connected = mqttClient.connect(
          clientId.c_str(),
          MQTT_USERNAME,
          MQTT_PASSWORD,
          statusTopic.c_str(),
          1,
          true,
          lwtPayload);
    } else {
      connected = mqttClient.connect(
          clientId.c_str(),
          statusTopic.c_str(),
          1,
          true,
          lwtPayload);
    }

    if (connected) {
      Serial.printf("[mqtt] connected to %s:%d\n", MQTT_HOST, MQTT_PORT);
      mqttClient.subscribe("mamoru/session/+/completed");
      publishHeartbeat();
      lastHeartbeatMs = millis();
      return;
    }

    Serial.printf("[mqtt] retry in 2s (rc=%d)\n", mqttClient.state());
    delay(2000);
  }
}

static void publishButtonEvent(const char *buttonCode, const char *action) {
  if (!mqttClient.connected()) {
    return;
  }

  JsonDocument doc;
  doc["button"] = buttonCode;
  doc["action"] = action;

  char payload[96];
  serializeJson(doc, payload, sizeof(payload));
  mqttClient.publish(buttonTopic.c_str(), payload);
  Serial.printf("[btn] %s -> %s\n", buttonCode, action);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, LOW);

  for (auto &btn : BUTTONS) {
    pinMode(btn.pin, INPUT_PULLUP);
  }

  buttonTopic = String("mamoru/device/") + MAMORU_DEVICE_ID + "/button";
  statusTopic = String("mamoru/device/") + MAMORU_DEVICE_ID + "/status";

  connectWiFi();
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
  connectMqtt();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    connectMqtt();
  }

  mqttClient.loop();

  unsigned long now = millis();

  for (auto &btn : BUTTONS) {
    bool reading = digitalRead(btn.pin);

    if (reading != btn.lastRawState) {
      btn.lastDebounceTime = now;
      btn.lastRawState = reading;
    }

    if ((now - btn.lastDebounceTime) > DEBOUNCE_MS && reading != btn.stableState) {
      btn.stableState = reading;
      if (btn.stableState == LOW) {
        publishButtonEvent(btn.code, "PRESS");
      } else {
        publishButtonEvent(btn.code, "RELEASE");
      }
    }
  }

  if (now - lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
    publishHeartbeat();
    lastHeartbeatMs = now;
  }
}
