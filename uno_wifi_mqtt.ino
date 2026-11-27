#include <WiFiS3.h>
#include <PubSubClient.h>
#include "secrets.h"

// 핀 번호 설정
const int PIN_SWITCH  = 2;  // 스위치 (INPUT_PULLUP)
const int PIN_IR      = 3;  // 적외선 장애물/감지 센서
const int PIN_LED     = 4;  // LED 출력
const int PIN_SPEAKER = 5;  // 피에조 부저/스피커 출력

// MQTT 브로커 설정 (HiveMQ 무료 공용 브로커)
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;

// 토픽 정의
String topicLedCmd     = String(TOPIC_PREFIX) + "/cmd/led";
String topicSpeakerCmd = String(TOPIC_PREFIX) + "/cmd/speaker";
String topicSensorStat = String(TOPIC_PREFIX) + "/status/sensor";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastPublishTime = 0;

void setup() {
  Serial.begin(115200);
  
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  pinMode(PIN_IR, INPUT);
  pinMode(PIN_LED, OUTPUT);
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

  // 1초마다 센서 상태(스위치, 적외선)를 서버로 전송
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
      mqttClient.subscribe(topicLedCmd.c_str());
      mqttClient.subscribe(topicSpeakerCmd.c_str());
    } else {
      Serial.print("실패 (rc=");
      Serial.print(mqttClient.state());
      Serial.println(") 3초 후 재시도");
      delay(3000);
    }
  }
}

// 웹 대시보드에서 제어 명령 수신 시 실행
void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  String topicStr = String(topic);

  if (topicStr == topicLedCmd) {
    digitalWrite(PIN_LED, (msg == "ON") ? HIGH : LOW);
  } 
  else if (topicStr == topicSpeakerCmd) {
    if (msg == "ON") {
      tone(PIN_SPEAKER, 1000); // 1kHz 경고음 출력
    } else {
      noTone(PIN_SPEAKER);
    }
  }
}

// 센서 상태 JSON 형태로 발행
void publishSensorState() {
  int swState = (digitalRead(PIN_SWITCH) == LOW) ? 1 : 0; // 눌림 = 1
  int irState = (digitalRead(PIN_IR) == LOW) ? 1 : 0;     // 감지 = 1 (센서에 따라 반전 가능)

  String payload = "{\"switch\":" + String(swState) + ",\"ir\":" + String(irState) + "}";
  mqttClient.publish(topicSensorStat.c_str(), payload.c_str());
}
