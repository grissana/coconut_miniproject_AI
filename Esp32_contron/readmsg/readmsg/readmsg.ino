#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <Stepper.h>
const char* ssid = "Grissana";
const char* password = "00000000";

const char* mqtt_server = "broker.netpie.io";
const int mqtt_port = 1883;
const char* mqtt_client = "12a2c927-a8a7-4199-a744-2e3136b3b62a";
const char* mqtt_username = "sfV5UX4RL9PQUpXiRhQehhMaaJqwLsEu";
const char* mqtt_password = "KkDfYhbH24E29CnqN8jmb7YAtTNv4pDU";

WiFiClient espClient;
PubSubClient client(espClient);

// ---------------- Servo ----------------
Servo servo1;
Servo servo2;
#define SERVO_PIN1 12
#define SERVO_PIN2 13

// ---------------- Stepper ----------------
#define STEPS_PER_REV 2048
#define IN1 14
#define IN2 32
#define IN3 15
#define IN4 33

// ---------------- Ultrasonic ----------------
#define TRIG_PIN 4
#define ECHO_PIN 5
long duration;
float distance;

// ---------------- GPIO ----------------
#define LED_PIN 2
#define RELAY_PIN 25
#define SW_PIN 26

int LEDstate = 0;
int relayState = 0;
bool netpieConnected = false;

Stepper stepperMotor(STEPS_PER_REV, IN1, IN3, IN2, IN4);
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.print("📩 "); 
  Serial.print(topic); 
  Serial.print(": "); 
  Serial.println(msg);

  // แปลง JSON
  StaticJsonDocument<512> doc;
  DeserializationError error = deserializeJson(doc, msg);
  if (error) {
    Serial.print("❌ JSON Parse Error: ");
    Serial.println(error.c_str());
    return;
  }

  // เข้าถึง array detected
  JsonArray detected = doc["detected"].as<JsonArray>();
  for (JsonObject objItem : detected) {
    const char* obj = objItem["object"];
    float conf = objItem["confidence"];

    // แยกข้อความตาม object
    if (strcmp(obj, "coco_1.0") == 0) {
      Serial.println("🥥 มะพร้าว หนึ่งชั้น");
    } else if (strcmp(obj, "coco_1.5") == 0) {
      Serial.println("🥥 มะพร้าว ชั้นครึ่ง");
    } else if (strcmp(obj, "coco_2.0") == 0) {
      Serial.println("🥥 มะพร้าว สองชั้น");
    } else {
      Serial.println("❓ ไม่รู้จักวัตถุ");
    }

    Serial.print("Confidence: ");
    Serial.println(conf);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to NETPIE...");
    if (client.connect(mqtt_client, mqtt_username, mqtt_password)) {
      Serial.println("Connected");
      client.subscribe("@msg/update");
    } else {
      Serial.print("Failed, rc=");
      Serial.print(client.state());
      Serial.println(" Try again in 5 seconds...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();
}
