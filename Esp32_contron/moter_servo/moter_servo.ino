#include <ESP32Servo.h>   // ไลบรารี Servo สำหรับ ESP32
#include <Stepper.h>      // ไลบรารี Stepper มาตรฐานของ Arduino

// ---------------- Servo ----------------
Servo servo1;   
Servo servo2;   

int servoPin1 = 13;   // Servo ตัวที่ 1
int servoPin2 = 14;   // Servo ตัวที่ 2

// ---------------- Stepper ----------------
#define STEPS_PER_REV 2048  // จำนวนสเต็ปต่อรอบของ 28BYJ-48
#define IN1  16
#define IN2  17
#define IN3  18
#define IN4  19

Stepper stepperMotor(STEPS_PER_REV, IN1, IN3, IN2, IN4);

void setup() {
  Serial.begin(115200);

  // Servo setup
  servo1.attach(servoPin1);
  servo2.attach(servoPin2);

  // Stepper setup
  stepperMotor.setSpeed(10);  // กำหนดความเร็ว (รอบต่อนาที)

  Serial.println("✅ Ready: 2 Servos + Stepper Motor");
}

void loop() {
  // ---------------- Servo หมุน ----------------
  servo1.write(0);
  servo2.write(0);
  Serial.println("Servo1 = 0°, Servo2 = 0°");
  delay(1000);

  servo1.write(90);
  servo2.write(90);
  Serial.println("Servo1 = 90°, Servo2 = 90°");
  delay(1000);

  servo1.write(180);
  servo2.write(180);
  Serial.println("Servo1 = 180°, Servo2 = 180°");
  delay(1000);

  // ---------------- Stepper หมุน ----------------
  Serial.println("Stepper → หมุนไปข้างหน้า 200 สเต็ป");
  stepperMotor.step(200);
  delay(1000);

  Serial.println("Stepper → หมุนกลับ 200 สเต็ป");
  stepperMotor.step(-200);
  delay(1000);
}
