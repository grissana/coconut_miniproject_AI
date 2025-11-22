#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ---------- WiFi ----------
const char* ssid = "HIN";
const char* password = "0994215436";

// ---------- MQTT ----------
const char* mqtt_server = "broker.netpie.io";
const int mqtt_port = 1883;
const char* mqtt_client = "12a2c927-a8a7-4199-a744-2e3136b3b62a";
const char* mqtt_username = "sfV5UX4RL9PQUpXiRhQehhMaaJqwLsEu";
const char* mqtt_password = "KkDfYhbH24E29CnqN8jmb7YAtTNv4pDU";

WiFiClient espClient;
PubSubClient client(espClient);

// ---------- Ultrasonic ----------
#define TRIG_PIN 4
#define ECHO_PIN 5
long duration;
float distance;

unsigned long lastUltrasonic = 0;

// ปิด Ultrasonic ชั่วคราว 3 วิ
bool ultrasonicEnabled = true;
unsigned long ultrasonicDisableTime = 0;

// ---------- Serial2 ----------
#define ARDUINO_TX 16
#define ARDUINO_RX 17

// ---------- ตัวแปรควบคุม servo ----------
bool actionRunning = false;
unsigned long actionStartTime = 0;
int actionType = 0;

// ---------- Callback ----------
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.println("📩 MQTT: " + msg);

  StaticJsonDocument<512> doc;
  if (deserializeJson(doc, msg)) {
    Serial.println("JSON Error");
    return;
  }

  if (!doc.containsKey("detected")) return;

  JsonArray detected = doc["detected"].as<JsonArray>();
  for (JsonObject obj : detected) {
    const char* name = obj["object"];

    // -------- coco_2.0 --------
    if (strcmp(name, "coco_2.0") == 0) {
      Serial2.println("SERVO1_90");
      Serial2.println("SERVO2_0");
      Serial.println("สั่ง: SERVO1_90 + SERVO2_0");

      actionRunning = true;
      actionStartTime = millis();
      actionType = 2; // 15 วิ
    }

    // -------- coco_1.5 --------
    else if (strcmp(name, "coco_1.5") == 0) {
      Serial2.println("SERVO2_90");
      Serial2.println("SERVO1_0");
      Serial.println("สั่ง: SERVO2_90 + SERVO1_0");

      actionRunning = true;
      actionStartTime = millis();
      actionType = 1; // 5 วิ
    }

    // -------- coco_1.0 --------
    else if (strcmp(name, "coco_1.0") == 0) {
      Serial2.println("SERVO1_0");
      Serial2.println("SERVO2_0");
      Serial.println("reset SERVO1_0 + SERVO2_0");
    }
  }

  // ---------- ส่ง start ทันทีเมื่อได้รับ MQTT ----------
  Serial2.println("start");
  Serial.println("ส่ง start (เมื่อได้รับ MQTT)");

  // ---------- ปิด Ultrasonic 3 วินาที ----------
  ultrasonicEnabled = false;
  ultrasonicDisableTime = millis();
}

// ---------- MQTT reconnect ----------
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting...");
    if (client.connect(mqtt_client, mqtt_username, mqtt_password)) {
      Serial.println("OK");
      client.subscribe("@msg/update");
    } else {
      Serial.print("Fail rc=");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, ARDUINO_TX, ARDUINO_RX);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi OK");

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// ---------- Loop ----------
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();

  // ---------- เปิด Ultrasonic หลังครบ 3 วิ ----------
  if (!ultrasonicEnabled && now - ultrasonicDisableTime >= 5000) {
    ultrasonicEnabled = true;
    Serial.println("🔔 Ultrasonic กลับมาทำงาน");
  }

  // ---------- เช็คเวลาของ servo ----------
  if (actionRunning) {
    if (actionType == 1 && now - actionStartTime >= 10000) {
      Serial2.println("SERVO2_0");
      Serial.println("ครบ 10 วิ → SERVO2_0");
      actionRunning = false;
    } else if (actionType == 2 && now - actionStartTime >= 18000) {
      Serial2.println("SERVO1_0");
      Serial.println("ครบ 18 วิ → SERVO1_0");
      actionRunning = false;
    }
  }

  // ---------- Ultrasonic ทำงานเฉพาะเมื่อเปิด ----------
  if (ultrasonicEnabled && now - lastUltrasonic >= 1000) {
    lastUltrasonic = now;

    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    duration = pulseIn(ECHO_PIN, HIGH);
    distance = duration * 0.034 / 2;

    Serial.print("Distance = ");
    Serial.println(distance);

    bool objectDetected = (distance >= 3 && distance <= 10);

    if (objectDetected)
      Serial2.println("stop");
    else
      Serial2.println("start");
  }
}
