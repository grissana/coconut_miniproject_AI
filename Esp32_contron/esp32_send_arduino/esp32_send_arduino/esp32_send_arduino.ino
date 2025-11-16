void setup() {
  Serial.begin(115200);    
  Serial2.begin(9600, SERIAL_8N1, 16, 17);  // TX=16, RX=17
  Serial.println("✅ ESP32 Serial Test Ready");
}

void loop() {
  // ---------- Servo1 ----------
  Serial2.println("SERVO1_90");  
  Serial.println("ส่งคำสั่ง: SERVO1_90");
  delay(2000);

  Serial2.println("SERVO1_0");  
  Serial.println("ส่งคำสั่ง: SERVO1_0");
  delay(2000);

  // ---------- Servo2 ----------
  Serial2.println("SERVO2_90");  
  Serial.println("ส่งคำสั่ง: SERVO2_90");
  delay(2000);

  Serial2.println("SERVO2_0");  
  Serial.println("ส่งคำสั่ง: SERVO2_0");
  delay(2000);

  // ---------- Stepper ----------
  Serial2.println("start");  
  Serial.println("ส่งคำสั่ง: start");
  delay(5000);
  Serial2.println("stop");  
  Serial.println("ส่งคำสั่ง: stop");
  delay(2000);
}
