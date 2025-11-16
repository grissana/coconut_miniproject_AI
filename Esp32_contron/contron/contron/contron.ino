#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ---------- WiFi ----------
const char* ssid = "Grissana";
const char* password = "00000000";

// ---------- MQTT (NETPIE) ----------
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
#define DIST_THRESHOLD 20.0  // cm

// ---------- Serial2 to Arduino ----------
#define ARDUINO_TX 16
#define ARDUINO_RX 17

// ---------- ตัวแปรสถานะ ----------
bool mqttReceived = false;  // มีข้อมูลจาก NETPIE
unsigned long lastUltrasonicTime = 0;
const unsigned long ultrasonicInterval = 100;

// ---------- MQTT Callback ----------
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.print("📩 "); Serial.print(topic); Serial.print(": "); Serial.println(msg);

  // ---------- แปลง JSON ----------
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, msg);
  if (error) {
    Serial.println("❌ JSON Parse Error");
    return;
  }

  // ---------- บอกว่ามีข้อมูลจาก NETPIE ----------
  mqttReceived = true;

  // ---------- Object detection จาก NETPIE ----------
  if (doc.containsKey("detected")) {
    JsonArray detected = doc["detected"].as<JsonArray>();
    for (JsonObject objItem : detected) {
      const char* obj = objItem["object"];
      if (strcmp(obj, "coco_2.0") == 0) {
        Serial2.println("SERVO1_90");
        Serial.println("ส่งคำสั่ง: SERVO1_90");
        Serial2.println("SERVO2_0");
        Serial.println("ส่งคำสั่ง: SERVO2_0");
      } else if (strcmp(obj, "coco_1.5") == 0) {
        Serial2.println("SERVO2_90");
        Serial.println("ส่งคำสั่ง: SERVO2_90");
        Serial2.println("SERVO1_0");
        Serial.println("ส่งคำสั่ง: SERVO1_0");
      } else if (strcmp(obj, "coco_1.0") == 0) {
        Serial2.println("SERVO1_0");
        Serial.println("ส่งคำสั่ง: SERVO1_0");
        Serial2.println("SERVO2_0");
        Serial.println("ส่งคำสั่ง: SERVO2_0");
      }
    }
  }
}

// ---------- MQTT Reconnect ----------
void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to NETPIE...");
    if (client.connect(mqtt_client, mqtt_username, mqtt_password)) {
      Serial.println("Connected");
      client.subscribe("@msg/update");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Try again in 5s");
      delay(5000);
    }
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, ARDUINO_TX, ARDUINO_RX);
  Serial.println("✅ ESP32 Ready");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // ---------- WiFi ----------
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.println(WiFi.localIP());

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// ---------- Loop ----------
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long currentMillis = millis();
  if (currentMillis - lastUltrasonicTime > ultrasonicInterval) {
    lastUltrasonicTime = currentMillis;

    // ---------- อ่าน Ultrasonic ----------
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    duration = pulseIn(ECHO_PIN, HIGH);
    distance = duration * 0.034 / 2;  // cm
    bool objectDetected = (distance <= DIST_THRESHOLD);

    // ---------- ตัดสินใจส่งคำสั่ง Stepper ----------
    if (mqttReceived) {
      Serial2.println("start");
      Serial.println("ส่งคำสั่ง: start (จาก NETPIE)");
      
    } else if (objectDetected) {
      Serial2.println("stop");
      Serial.println("ส่งคำสั่ง: stop (Ultrasonic detect)");
    } else {
      Serial2.println("start");
      Serial.println("ส่งคำสั่ง: start (ไม่มีวัตถุ)");
    }
    delay(1000);
    mqttReceived = false;  // รีเซ็ต flag
  }
}
