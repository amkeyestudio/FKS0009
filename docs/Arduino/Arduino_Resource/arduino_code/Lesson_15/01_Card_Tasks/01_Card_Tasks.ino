#include <ESP32Servo.h>
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Pan-tilt servo =====
// Mounting B: camera on the pan-tilt, leveled to 90 degrees at startup so the lens faces forward
#define PAN_SERVO_PIN 42  // Pan-tilt servo
#define PAN_CENTER    90  // Straight ahead, camera level

// ===== Vision module serial port =====
// Development board RX <- module TX, development board TX -> module RX, common ground required
#define CAM_RX 18  // Development board RX pin
#define CAM_TX 17  // Development board TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Action parameters =====
#define SPEED_MOVE     150  // Forward speed
#define SPEED_TURN_OUT 150  // Outer wheel speed when turning
#define SPEED_TURN_IN   50  // Inner wheel speed when turning
#define SPEED_SPIN     150  // Turn-around speed
#define ACTION_TIME   1000  // Forward / turn duration in ms
#define UTURN_TIME    1500  // Turn-around duration in ms, fine-tune for your car

// ===== Debug switch =====
// 1 prints the recognized card name, 0 turns it off
#define DEBUG_OUT 1

// ===== Expression numbers =====
// Using numbers lets showFace() detect expression changes and avoid redundant display writes
#define FACE_EYES  0  // Standby: eyes
#define FACE_SMILE 1  // Card recognized: smiley

// 16 bytes correspond to 16 columns, each byte's 8 bits to 8 rows in a column, bit0 is the top row

// Standby: two square eyes, columns 4/5 and 10/11 lit on rows 2-4
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: shown when a card is recognized
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance
Servo panServo;               // Pan-tilt servo

// Name of the card last executed, to tell a held card from a new one
String lastCard = "";

// Current expression, -1 means not shown
int curFace = -1;

void setup() {
#if DEBUG_OUT
  // Debug serial port, not compiled when DEBUG_OUT is 0
  Serial.begin(115200);
#endif

  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  showFace(FACE_EYES);  // Show standby expression

  // Motor pins: direction pins as outputs, speed pins on PWM
  pinMode(MOTOR_BIN, OUTPUT);      // Right wheel direction
  pinMode(MOTOR_AIN, OUTPUT);      // Left wheel direction
  ledcAttach(MOTOR_BEN, 1000, 8);  // Right wheel PWM: 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);  // Left wheel PWM
  stopCar();                       // Stop at power-on

  // Pan-tilt: level the lens straight ahead at startup (Mounting B)
  ESP32PWM::allocateTimer(0);                 // Allocate LEDC timer
  panServo.setPeriodHertz(50);                // 50 Hz
  panServo.attach(PAN_SERVO_PIN, 500, 2500);  // IO42, 500-2500 us pulse width
  panServo.write(PAN_CENTER);                 // Level straight ahead
  delay(300);                                 // Wait for servo

  // Start the vision module in card recognition mode
  aiCam.begin();          // Open Serial2 and bind pins
  aiCam.setMode("card");  // Send MODE:CARD

  delay(1000);  // Wait for the mode switch to finish
}

// ===== Main loop =====
// Each round: read serial -> check for a new card -> act or stop
void loop() {
  aiCam.readSerial();  // Drain serial and update buffer

  String card = aiCam.getCard();  // Current card name, empty means no card

  // No card: clear lastCard to unlock, stop, and restore the standby expression
  if (card.length() == 0) {
    lastCard = "";          // Allow next card to trigger
    stopCar();              // Stop
    showFace(FACE_EYES);    // Standby expression
    delay(20);
    return;                 // End this round
  }

  // Same card still held: skip, do not repeat
  if (card == lastCard) {
    delay(20);
    return;
  }

  // New card: record first, then act, to avoid repeat triggers during the action
  lastCard = card;    // Record this card
  doTask(card);       // Run action, blocking until done
  aiCam.flushInput(); // Discard buffered old frames
  delay(20);
}

// ===== Task execution =====
// Four traffic cards each run one action, auto-stop when time is up
//   STRAIGHT forward: both wheels forward at the same speed
//   LEFT:   left 50 / right 150, arc left
//   RIGHT:  left 150 / right 50, arc right
//   UTURN:  spin left about 180 degrees in place
void doTask(String card) {
  showFace(FACE_SMILE);  // Show smiley

  // Convert to uppercase before comparing, tolerant of case in replies
  String key = card;
  key.trim();        // Trim whitespace
  key.toUpperCase(); // Uppercase

#if DEBUG_OUT
  Serial.print("Card recognized: ");
  Serial.println(key);
#endif

  if (key == "STRAIGHT") {
    goForward(SPEED_MOVE);                        // Forward: both wheels same speed
  } else if (key == "LEFT") {
    driveMotors(SPEED_TURN_IN, SPEED_TURN_OUT);   // Left slow, right fast, arc left
  } else if (key == "RIGHT") {
    driveMotors(SPEED_TURN_OUT, SPEED_TURN_IN);   // Left fast, right slow, arc right
  } else if (key == "UTURN") {
    spinLeft(SPEED_SPIN);                         // Spin left in place to turn around
  } else {
    return;  // Not a known card, do nothing
  }

  // Known card holds its action for the set duration, then stops
  delay(key == "UTURN" ? UTURN_TIME : ACTION_TIME);
  stopCar();  // Stop when time is up
}

// ===== Dot matrix display =====
// Only write to the display when the expression changes
// Each display write sends 20+ bytes over software I2C; frequent calls slow the main loop
void showFace(int face) {
  if (face == curFace) return;  // Unchanged
  curFace = face;               // Record expression

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}

// Write a 16-byte font pattern into the display memory
// Flow: write-data command -> start address -> send 16 bytes -> turn on display
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write-data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: start at address 0
  IIC_start();
  IIC_send(0xC0);

  // Write 16 columns in a row
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();

  // 0x8A: turn on display
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Start condition: DIN falls while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is LOW, sample on the rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Clock LOW, set up data
    delayMicroseconds(3);

    // Send bits starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Clock HIGH, module samples
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right for next bit
  }
}

// Stop condition: DIN rises while CLK is HIGH
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
}

// ===== Motor driver =====
// Channel A drives the left wheel, channel B the right wheel
// leftSpeed goes to channel A, rightSpeed to channel B
// Clamp to +/-255 first, then use the absolute value as duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Clamp left
  rightSpeed = constrain(rightSpeed, -255, 255);  // Clamp right

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // HIGH: forward
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // LOW: reverse
    ledcWrite(MOTOR_BEN, -rightSpeed); // Absolute value; direction from direction pin
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // HIGH: forward
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // LOW: reverse
    ledcWrite(MOTOR_AEN, -leftSpeed); // Duty uses absolute value
  }
}

// Basic actions
// Single speed argument, both wheels get the same value
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Spin left in place
void stopCar()             { driveMotors(0, 0); }            // Stop: duty to zero