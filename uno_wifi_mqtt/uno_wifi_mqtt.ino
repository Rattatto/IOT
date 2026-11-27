#include <WiFiS3.h>
#include <PubSubClient.h>
#include "secrets.h"

// 변경된 핀 번호 설정
const int PIN_SWITCH     = 5;   // 스위치 (D5, INPUT_PULLUP)
const int PIN_LED_RED    = 7;   // 적색 LED (D7)
const int PIN_LED_YELLOW = 8;   // 황색 LED (D8)
const int PIN_SPEAKER    = 10;  // 스피커 (D10)

// MQTT 브로커 설정
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

// 토픽 정의
String topicRedCmd     = String(TOPIC_PREFIX) + "/cmd/led/red";
String topicYellowCmd  = String(TOPIC_PREFIX) + "/cmd/led/yellow";
String topicSpeakerCmd = String(TOPIC_PREFIX) + "/cmd/speaker";
String topicSensorStat = String(TOPIC_PREFIX) + "/status/sensor";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastPublishTime = 0;

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_SPEAKER, OUTPUT);

  connectWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMqtt();
  }
  mqttClient.loop();

  // 1초마다 스위치 상태만 전송
  if (millis() - lastPublishTime > 1000) {
    lastPublishTime = millis();
    publishSensorState();
  }
}

void connectWiFi() {
  Serial.print("AP 연결 중: ");
  Serial.println(WIFI_SSID);
  while (WiFi.begin(WIFI_SSID, WIFI_PASS) != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.print("\nWi-Fi 연결 완료! IP: ");
  Serial.println(WiFi.localIP());
}

void reconnectMqtt() {
  while (!mqttClient.connected()) {
    Serial.print("MQTT 브로커 접속 시도...");
    String clientId = "UnoR4-" + String(random(0xffff), HEX);
    
    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("성공");
      mqttClient.subscribe(topicRedCmd.c_str());
      mqttClient.subscribe(topicYellowCmd.c_str());
      mqttClient.subscribe(topicSpeakerCmd.c_str());
    } else {
      Serial.print("실패 (rc=");
      Serial.print(mqttClient.state());
      Serial.println(") 3초 후 재시도");
      delay(3000);
    }
  }
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  String topicStr = String(topic);

  if (topicStr == topicRedCmd) {
    digitalWrite(PIN_LED_RED, (msg == "ON") ? HIGH : LOW);
  } 
  else if (topicStr == topicYellowCmd) {
    digitalWrite(PIN_LED_YELLOW, (msg == "ON") ? HIGH : LOW);
  }
  else if (topicStr == topicSpeakerCmd) {
    if (msg == "ON") {
      tone(PIN_SPEAKER, 1000);
    } else {
      noTone(PIN_SPEAKER);
    }
  }
}

void publishSensorState() {
  // INPUT_PULLUP 기준: 눌렸을 때 LOW(1), 뗐을 때 HIGH(0)
  int swState = (digitalRead(PIN_SWITCH) == LOW) ? 1 : 0;

  String payload = "{\"switch\":" + String(swState) + "}";
  mqttClient.publish(topicSensorStat.c_str(), payload.c_str());
}