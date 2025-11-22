#include <Servo.h>

// ---------- Servo ----------
Servo servo1;
Servo servo2;
#define SERVO_PIN1 5
#define SERVO_PIN2 6

// ---------- Stepper ----------
int phase1 = 8;
int phase2 = 9;
int phase3 = 10;
int phase4 = 11;

// ---------- Stepper Control ----------
bool stepperRunning = false;

void stepperStep(int steps, int delayTime) {
  for (int n = 0; n < steps; n++) {
    digitalWrite(phase1, HIGH);
    digitalWrite(phase2, LOW);
    digitalWrite(phase3, LOW);
    digitalWrite(phase4, LOW);
    delay(delayTime);
    digitalWrite(phase1, LOW);
    digitalWrite(phase2, HIGH);
    digitalWrite(phase3, LOW);
    digitalWrite(phase4, LOW);
    delay(delayTime);
    digitalWrite(phase1, LOW);
    digitalWrite(phase2, LOW);
    digitalWrite(phase3, HIGH);
    digitalWrite(phase4, LOW);
    delay(delayTime);
    digitalWrite(phase1, LOW);
    digitalWrite(phase2, LOW);
    digitalWrite(phase3, LOW);
    digitalWrite(phase4, HIGH);
    delay(delayTime);
    if (!stepperRunning) break;  // หยุดถ้า flag = false
  }
}

void setup() {
  Serial.begin(9600);  // รับคำสั่งจาก ESP32

  // ---------- Servo ----------
  servo1.attach(SERVO_PIN1);
  servo2.attach(SERVO_PIN2);

  // ---------- Stepper Pins ----------
  pinMode(phase1, OUTPUT);
  pinMode(phase2, OUTPUT);
  pinMode(phase3, OUTPUT);
  pinMode(phase4, OUTPUT);

  Serial.println("✅ Arduino Ready: 2 Servo + Stepper");
}

void loop() {
  // ---------- อ่านคำสั่งจาก ESP32 ----------
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    Serial.print("รับคำสั่ง: ");
    Serial.println(cmd);

    // ---------- Servo ----------
    if (cmd == "SERVO1_90") {
      servo1.write(150);
    } else if (cmd == "SERVO1_0") {
      servo1.write(95);
    } else if (cmd == "SERVO2_90") {
      servo2.write(20);
    } else if (cmd == "SERVO2_0") {
      servo2.write(95);
    }

    // ---------- Stepper ----------
    else if (cmd == "start")
      stepperRunning = true;
    else if (cmd == "stop") stepperRunning = false;
  }

  // ---------- หมุน Stepper ถ้า flag = true ----------
  if (stepperRunning) stepperStep(20, 5);  // หมุนทีละ 1 step
}
