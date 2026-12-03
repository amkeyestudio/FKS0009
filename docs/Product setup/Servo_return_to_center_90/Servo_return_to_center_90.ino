#include <ESP32Servo.h>

// Servo signal pin: 42 for the pan-tilt, 11 for the gripper
const int SERVO_PIN = 42; 

Servo myServo;

void setup() {
  Serial.begin(115200);
  
  // Give the ESP32 hardware timers to the servo library
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  
  // Standard servo PWM runs at 50 Hz
  myServo.setPeriodHertz(50);
  
  // Attach the pin and set the pulse range (a common 180° servo uses 500us ~ 2500us)
  myServo.attach(SERVO_PIN, 500, 2500);
  
  // Turn to 90 degrees (center)
  myServo.write(90);
  Serial.println("Servo centered at 90 degrees. You can mount the horn now.");
}

void loop() {
  // Hold at 90 degrees
  delay(1000);
}
