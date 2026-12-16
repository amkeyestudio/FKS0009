### Lesson 8: The All-in-One Wi-Fi Car

#### **8.1 Introduction:**

![](media/lesson_intro_08.jpg)

What happens when every skill so far goes into one car? Manual driving, line following, obstacle avoidance and follow-me — four modes, switchable from a single web page, with the matrix changing expressions and the pan-tilt and gripper adjustable on the fly. It is the longest program in the book and the most rewarding: getting four modes to coexist peacefully is the whole trick.

#### **8.2 Parts List:**

Parts used in this lesson:

| ESP32-S3 development board ×1 | DRV8835 motor expansion board ×1 | Mini tracked tank robot bottom assembly ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_03.png) | ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| Ultrasonic module ×1 | 8×16 LED dot matrix display ×1 | 9G servo (180°) ×1 |
| ![](../media/kit_05.png) | ![](../media/kit_06.png) | ![](../media/kit_13.png) |
| 5-channel IIC line-tracking sensor module ×1 | 2.4 GHz Wi-Fi router or phone hotspot ×1 | Large mechanical gripper (partially assembled) ×1 |
| ![](../media/kit_39.png) | ![](media/wifi.png) | ![](../media/kit_08.png) |

**⚠️All parts were assembled in Chapter 2; this table is only for reference and nothing needs to be taken apart. The wiring notes below only show how the connections are made, also for reference — no disassembly is needed. For the full parts list, see 1.4 Kit Contents.**

#### **8.3 Experiment: Wi-Fi Multi-Function Car**


Code from the earlier lessons comes together here in one sketch: manual remote control, line tracking, obstacle avoidance and following, four modes switched on the same web page, with the dot matrix changing expression to match and the pan-tilt and gripper always at your command. The longest program in the book — the hard part is getting the four modes to coexist.



##### **8.3.1 Expected Behavior:**


After power-on the serial port prints: `Board IP: 172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_15.png)

The phone page has four mode buttons at the top, with direction keys and pan-tilt and gripper controls below.

| Mode | Dot matrix | Behavior |
| --- | --- | --- |
| Manual | Smiley | Drive with the direction keys; stops 1.5 s after release |
| Line tracking | Screen off | Follows the line on its own; the page can still switch modes |
| Obstacle avoidance | Exclamation mark | Stops at obstacles, looks left and right, then steers around |
| Following | Heart | Follows your hand 30–50 cm in front |

All four modes can be switched at any time. Every mode request calls `setMode()`, which stops the motors and returns the pan-tilt to 90° even if the mode is unchanged; in avoidance mode the pan-tilt also returns to center at the end of each right look (the `AV_RIGHT` step).

![](media/08.gif)

**Screenshot of the web page:**

![](media/A15-1.jpg)


##### **8.3.2 Test Code:**

:::{admonition} Note
:class: note
**Change one thing before uploading**: replace `ssid` and `password` at the top of the code with your own Wi-Fi name and password, or the connection will fail.

Two more conditions must both hold: the Wi-Fi must be **2.4 GHz** (the board does not support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser cannot open the board's IP address.

**This lesson's project has two files**: `WiFi_MultiFunction.ino` and `webpage.h`. All the web page HTML lives in `webpage.h`; the `.ino` holds only the Arduino logic. Put both files in the same folder — compilation fails if either is missing.
:::


```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <PCF8574.h>
#include "webpage.h"  // Web page content

// ===== Wi-Fi =====
// Only 2.4 GHz is supported
const char* ssid = "Your WiFi name";
const char* password = "Your WiFi password";

// ===== Global objects =====
WebServer server(80);  // Web server
Servo myClaw;          // Gripper servo
Servo myPan;           // Pan-tilt servo

// ===== Motor pins =====
// Channel A drives the left wheel, channel B the right wheel (verified on the car)
// A/B are driver board channel numbers, not left/right
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Dot matrix pins =====
// 8x16 dot matrix, software-simulated timing, no device address
// Shares io8/io9 with the line-tracking module's SDA/SCL
// Only refresh the display when switching modes to avoid interfering with the line-tracking bus
#define CLK_Pin 9   // Clock, connect to dot matrix CLK
#define DIN_Pin 8   // Data, connect to dot matrix DIN

// ===== Ultrasonic pins =====
const int trigPin = 13;  // Trigger
const int echoPin = 12;  // Echo

// ===== Servos =====
const int PAN_PIN  = 42;           // Pan-tilt servo
const int CLAW_PIN = 11;           // Gripper servo
const int CLAW_OPEN_ANGLE  = 125;  // Open
const int CLAW_CLOSE_ANGLE = 65;   // Closed
const int SERVO_STEP = 15;         // Pan-tilt step angle per move
int servoAngle = CLAW_CLOSE_ANGLE; // Current gripper angle, closed on power on
int panAngle = 90;                 // Current pan-tilt angle, faces straight ahead on power on
                                   // 0° points right, 180° points left

// ===== Line-tracking module (PCF8574) =====
PCF8574 pcf8574(0x20);
#define OUTA P4  // Far left
#define OUTB P0  // Left
#define OUTC P1  // Center
#define OUTD P2  // Right
#define OUTE P3  // Far right

const int BASE_SPEED = 115;  // Line-tracking straight speed
const int SPIN_SPEED = 125;  // Outer wheel speed for sharp turns
const int INNER_SPEED = 95;  // Inner wheel for sharp turns (reverse)
uint8_t lastDir = 0;         // 0 straight, 1 line on left, 2 line on right
unsigned long lostStartTime = 0;

// Dot matrix and line tracking share io8/io9, exclusively by mode:
//   Line-tracking mode -> display off, io8/io9 go to I2C
//   Other modes -> release I2C, io8/io9 go to dot matrix

// ===== Following parameters =====
const long safeDistance = 30;        // 30-50: following
const long closeDistanceFollow = 10; // Less than 10: back up
const long maxDistance = 50;         // Greater than 50: target lost

// ===== Obstacle avoidance parameters =====
const long closeDistanceAvoid = 15;  // Less than 15: treated as an obstacle
long leftDistance = 0;               // Left-side distance
long rightDistance = 0;              // Right-side distance

// ===== Operating modes =====
String carMode = "manual";  // Modes: manual / line / avoid / follow

// Manual mode command timeout (ms)
#define MANUAL_TIMEOUT 1500
unsigned long lastCmdTime = 0;

// Obstacle avoidance state machine, avoids blocking the web page
enum AvoidStep { AV_GO, AV_LEFT, AV_RIGHT, AV_TURN, AV_TURNING };
AvoidStep avStep = AV_GO;
unsigned long avTime = 0;

// ===== Dot matrix font bitmaps =====
// 16 bytes correspond to 16 columns, each byte's 8 bits to 8 rows in a column, 1 = on, 0 = off

// Smiley: manual
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Down arrow: spare for line tracking
// Display off in current line-tracking mode, not used for now
unsigned char arrow_down[] = {
  0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7E, 0xFE,
  0xFE, 0x7E, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
};

// Exclamation mark: obstacle avoidance
unsigned char alert_sign[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5F,
  0x5F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Heart: following
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
  0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
};

// ===== Dot matrix driver (software-simulated timing) =====

// Start condition: DIN pulled LOW while CLK is HIGH
void IIC_start() {
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// Send one byte, LSB first: set data while CLK is LOW, sample when HIGH
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(5);

    if (send_data & 0x01) digitalWrite(DIN_Pin, HIGH);
    else                  digitalWrite(DIN_Pin, LOW);
    delayMicroseconds(5);

    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(5);

    send_data = send_data >> 1;
  }
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
}

// Stop condition: DIN pulled HIGH while CLK is HIGH
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(5);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(5);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(5);
}

// Write 16 bytes to the display buffer and turn the display on
// Just refresh the display, no bus ownership handling, about 3 ms
void matrix_write(unsigned char matrix_value[]) {
  // 0x40: write data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: start writing from column 0
  IIC_start();
  IIC_send(0xC0);
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();

  // 0x8F: display on, maximum brightness
  IIC_start();
  IIC_send(0x8F);
  IIC_end();
}

// 0x80: display off, display buffer contents retained
void matrix_off() {
  IIC_start();
  IIC_send(0x80);
  IIC_end();
}

// After refresh, pins remain with the dot matrix (not returned to I2C)
void matrix_show(unsigned char matrix_value[]) {
  Wire.end();                     // Release io8/io9 from I2C use
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  matrix_write(matrix_value);     // Write to display
}

// Handle the dot matrix according to mode
// Line-tracking mode turns display off and hands io8/io9 to I2C
void showModeIcon() {
  if (carMode == "line") {
    Wire.end();
    pinMode(CLK_Pin, OUTPUT);
    pinMode(DIN_Pin, OUTPUT);
    matrix_off();                 // Turn display off

    Wire.begin();                 // Hand io8/io9 to line tracking
    Wire.setClock(400000);
    pcf8574.begin();
    return;
  }

  // Other modes do not use I2C
  if (carMode == "manual")     matrix_show(smile);       // Manual: smiley
  else if (carMode == "avoid") matrix_show(alert_sign);  // Obstacle avoidance: exclamation mark
  else                         matrix_show(heart);       // Following: heart
}

// ===== Motor control =====

// Only write PWM, do not handle direction
// Parameters are left/right wheels, mapped internally to channels A/B
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);    // Channel A: left wheel
  ledcWrite(MOTOR_BEN, rightSpeed);   // Channel B: right wheel
}

// Signed speed: forward / reverse
// Parameters are left/right wheels, mapped internally to channels A/B
// Used in line-tracking mode
void driveLine(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }

  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }
}

// Forward: direction pin HIGH
void forward(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_BIN, HIGH);
  digitalWrite(MOTOR_AIN, HIGH);
  setMotor(leftSpeed, rightSpeed);
}

// Backward: direction pin LOW
void back(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_BIN, LOW);
  digitalWrite(MOTOR_AIN, LOW);
  setMotor(leftSpeed, rightSpeed);
}

// Turn left: right wheel forward, left wheel reverse
void left(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_BIN, HIGH);
  digitalWrite(MOTOR_AIN, LOW);
  setMotor(leftSpeed, rightSpeed);
}

// Turn right: right wheel reverse, left wheel forward
void right(int leftSpeed, int rightSpeed) {
  digitalWrite(MOTOR_BIN, LOW);
  digitalWrite(MOTOR_AIN, HIGH);
  setMotor(leftSpeed, rightSpeed);
}

// Stop
void stopMotor() {
  setMotor(0, 0);
}

// ===== Ultrasonic distance measurement =====
int getDistance() {
  long duration;
  int distance;

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // 25 ms timeout to avoid blocking when there is no echo
  duration = pulseIn(echoPin, HIGH, 25000);
  distance = duration * 0.034 / 2;

  if (distance < 2 || distance > 300) {
    distance = 0;  // Out of range, set invalid
  }
  return distance;
}

// ===== 1. Line-tracking mode =====
void runLine() {
  static unsigned long lastRead = 0;
  if (millis() - lastRead < 5) return;  // Read once every 5 ms
  lastRead = millis();

  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  int A = !val.p4;
  int B = !val.p0;
  int C = !val.p1;
  int D = !val.p2;
  int E = !val.p3;

  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  if (state != 0) {
    lostStartTime = 0;  // On the line, clear the line-lost timer
  }

  switch (state) {
    case 0b00100:
    case 0b01110:
    case 0b11111:
      driveLine(BASE_SPEED, BASE_SPEED);      // Centered, go straight
      lastDir = 0;
      break;

    case 0b01100:
      driveLine(85, BASE_SPEED);              // Left of line: slow left wheel
      lastDir = 1;
      break;

    case 0b01000:
    case 0b11100:
      driveLine(45, SPIN_SPEED);              // Far left of line
      lastDir = 1;
      break;

    case 0b11000:
    case 0b10000:
      driveLine(-INNER_SPEED, SPIN_SPEED);    // Far left: spin left in place
      lastDir = 1;
      break;

    case 0b00110:
      driveLine(BASE_SPEED, 85);              // Right of line: slow right wheel
      lastDir = 2;
      break;

    case 0b00010:
    case 0b00111:
      driveLine(SPIN_SPEED, 45);              // Far right of line
      lastDir = 2;
      break;

    case 0b00011:
    case 0b00001:
      driveLine(SPIN_SPEED, -INNER_SPEED);    // Far right: spin right in place
      lastDir = 2;
      break;

    case 0b00000:                             // All sensors off the line
      if (lostStartTime == 0) {
        lostStartTime = millis();
      }
      if (millis() - lostStartTime < 1500) {
        if (lastDir == 1)      driveLine(-INNER_SPEED, SPIN_SPEED);
        else if (lastDir == 2) driveLine(SPIN_SPEED, -INNER_SPEED);
        else                   stopMotor();
      } else {
        stopMotor();                          // Not found before timeout, stop
      }
      break;

    default:
      break;
  }
}

// ===== 2. Following mode =====
void runFollow() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck < 100) return;
  lastCheck = millis();

  long d = getDistance();

  if (d > safeDistance && d <= maxDistance) {
    forward(150, 150);                        // 30-50 cm: go forward
  } else if (d < closeDistanceFollow && d > 0) {
    back(105, 150);                           // Less than 10 cm: back up
  } else {
    stopMotor();                              // Stop otherwise
  }
}

// ===== 3. Obstacle avoidance mode =====
// State machine executes step by step, no blocking
void runAvoidance() {
  switch (avStep) {
    case AV_GO: {
      long d = getDistance();
      if (d > 0 && d <= closeDistanceAvoid) {
        stopMotor();
        panAngle = 180;
        myPan.write(panAngle);        // Pan-tilt turns left
        avTime = millis();
        avStep = AV_LEFT;
      } else {
        forward(150, 150);            // No obstacle, go forward
      }
      break;
    }

    case AV_LEFT:
      if (millis() - avTime >= 300) { // Wait for servo to settle before measuring
        leftDistance = getDistance();
        panAngle = 0;
        myPan.write(panAngle);        // Pan-tilt turns right
        avTime = millis();
        avStep = AV_RIGHT;
      }
      break;

    case AV_RIGHT:
      if (millis() - avTime >= 300) {
        rightDistance = getDistance();
        panAngle = 90;
        myPan.write(panAngle);        // Pan-tilt returns to center
        avTime = millis();
        avStep = AV_TURN;
      }
      break;

    case AV_TURN:
      if (millis() - avTime >= 100) {
        if (leftDistance > rightDistance) left(255, 255);   // Turn toward the side with more space
        else                              right(255, 255);
        avTime = millis();
        avStep = AV_TURNING;
      }
      break;

    case AV_TURNING:
      if (millis() - avTime >= 500) { // Re-measure 0.5 s after turning
        stopMotor();
        avStep = AV_GO;
      }
      break;
  }
}

// ===== Mode switching =====
void setMode(String m) {
  if (m == "manual" || m == "line" || m == "avoid" || m == "follow") {
    bool changed = (carMode != m);   // Whether the mode actually changed
    carMode = m;
    stopMotor();      // Stop before changing mode
    avStep = AV_GO;
    lostStartTime = 0;
    panAngle = 90;
    myPan.write(90);  // Pan-tilt returns to center
    lastCmdTime = millis();

    Serial.print("Switched to mode: ");
    Serial.println(carMode);

    // Only refresh the display when the mode changes
    // Avoid repeatedly occupying the line-tracking I2C bus
    if (changed) showModeIcon();
  }
}

// ===== Web page request handling =====
void handleCmd() {
  // Mode switch request
  if (server.hasArg("mode")) {
    setMode(server.arg("mode"));
    server.send(200, "text/plain", "OK");
    return;
  }

  // Action command
  String moveCommand = server.arg("move");

  // Pan-tilt and gripper: available in any mode
  if (moveCommand == "servo_plus") {
    panAngle = min(180, panAngle + SERVO_STEP);   // Turn left
    myPan.write(panAngle);
  }
  else if (moveCommand == "servo_minus") {
    panAngle = max(0, panAngle - SERVO_STEP);     // Turn right
    myPan.write(panAngle);
  }
  else if (moveCommand == "claw_open") {
    servoAngle = CLAW_OPEN_ANGLE;
    myClaw.write(servoAngle);
  }
  else if (moveCommand == "claw_close") {
    servoAngle = CLAW_CLOSE_ANGLE;
    myClaw.write(servoAngle);
  }
  else {
    // Driving command: switch back to manual first, then execute
    // Order cannot be reversed, setMode includes a stop
    if (carMode != "manual") {
      setMode("manual");
    }
    lastCmdTime = millis();

    if (moveCommand == "forward")       forward(180, 180);
    else if (moveCommand == "backward") back(180, 180);
    else if (moveCommand == "left")     left(180, 180);
    else if (moveCommand == "right")    right(180, 180);
    else if (moveCommand == "stop")     stopMotor();
  }

  server.send(200, "text/plain", "OK");
}

// ===== Initialization =====
void setup() {
  Serial.begin(115200);
  delay(500);

  // 1. Dot matrix: set both lines idle, then refresh
  // I2C is not initialized yet, call matrix_write directly
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  matrix_write(smile);

  // 2. Motors
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopMotor();

  // 3. Ultrasonic
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // 4. Two servos
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);

  myPan.setPeriodHertz(50);
  myPan.attach(PAN_PIN, 500, 2500);
  myPan.write(90);

  myClaw.setPeriodHertz(50);
  myClaw.attach(CLAW_PIN, 500, 2500);
  myClaw.write(servoAngle);

  // 5. Line-tracking module
  Wire.begin();
  Wire.setClock(400000);
  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  // 6. Wi-Fi
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("Board IP: ");
  Serial.println(WiFi.localIP());

  // 7. Web page routes
  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });
  server.on("/cmd", handleCmd);
  server.on("/distance", []() {
    server.send(200, "text/plain", String(getDistance()));
  });

  server.begin();
  Serial.println("Web server started, default manual mode");
}

// ===== Main loop =====
void loop() {
  server.handleClient();  // Handle web page requests

  if (carMode == "line") {
    runLine();
  } else if (carMode == "avoid") {
    runAvoidance();
  } else if (carMode == "follow") {
    runFollow();
  } else {
    // Manual mode: stop on timeout
    if (millis() - lastCmdTime > MANUAL_TIMEOUT) {
      stopMotor();
    }
  }
}
```

##### **8.3.3 Flowchart:**


The main loop dispatches by mode; `carMode` decides which of the four is running:

![](media/multi_mode_flow.png)


##### **8.3.4 Code Explanation:**


**(1) Take the pins back from hardware I2C before drawing**

```cpp
// After refresh, pins remain with the dot matrix (not returned to I2C)
void matrix_show(unsigned char matrix_value[]) {
  Wire.end();                     // Release io8/io9 from I2C use
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  matrix_write(matrix_value);     // Write to display
}
```

The matrix uses software timing on IO8 (DIN) and IO9 (CLK); the line sensor uses hardware I2C on the same pins (SDA/SCL), so only one can be active. `Wire.end()` shuts down the I2C peripheral and returns the pins to ordinary GPIO; only then can `pinMode` and the software timing take over. Without it, `digitalWrite()` changes a level but the I2C peripheral still attached to that line pulls it back, giving a garbled or dark display. The function does not hand the bus back afterwards — the pins stay with the matrix until the next line scan.

**(2) Line mode turns the display off and returns the bus**

```cpp
// Handle the dot matrix according to mode
// Line-tracking mode turns display off and hands io8/io9 to I2C
void showModeIcon() {
  if (carMode == "line") {
    Wire.end();
    pinMode(CLK_Pin, OUTPUT);
    pinMode(DIN_Pin, OUTPUT);
    matrix_off();                 // Turn display off

    Wire.begin();                 // Hand io8/io9 to line tracking
    Wire.setClock(400000);
    pcf8574.begin();
    return;
  }

  // Other modes do not use I2C
  if (carMode == "manual")     matrix_show(smile);       // Manual: smiley
  else if (carMode == "avoid") matrix_show(alert_sign);  // Obstacle avoidance: exclamation mark
  else                         matrix_show(heart);       // Following: heart
}
```

Turning the display off also needs the matrix's software timing, so `Wire.end()` comes first; once off, `Wire.begin()` hands IO8/IO9 back to the line sensor and the code re-applies 400 kHz and re-initializes the PCF8574 before returning. Line mode shows no icon at all. `matrix_off()` sends `0x80`, which blanks the screen but keeps the frame buffer; switching back sends `0x8F` and the icon reappears.

**(3) Reset on mode change; ignore repeated clicks**

```cpp
// ===== Mode switching =====
void setMode(String m) {
  if (m == "manual" || m == "line" || m == "avoid" || m == "follow") {
    bool changed = (carMode != m);   // Whether the mode actually changed
    carMode = m;
    stopMotor();      // Stop before changing mode
    avStep = AV_GO;
    lostStartTime = 0;
    panAngle = 90;
    myPan.write(90);  // Pan-tilt returns to center
    lastCmdTime = millis();

    Serial.print("Switched to mode: ");
    Serial.println(carMode);

    // Only refresh the display when the mode changes
    // Avoid repeatedly occupying the line-tracking I2C bus
    if (changed) showModeIcon();
  }
}
```

The name is validated against the four legal modes. A switch may find the previous mode in any intermediate state — still driving, pan stuck at 180 degrees, lost-line timer half gone — so the code stops the motors, resets the avoidance state machine, clears the lost-line timer and centers the pan together. `lastCmdTime = millis()` belongs here too: without it a fresh switch is immediately timed out and manual mode stops, looking like 'the button did nothing'. `changed` prevents ten clicks on the same button from re-initializing I2C ten times and interrupting line sampling.

**(4) Each mode keeps its own clock; no delay()**

```cpp
// ===== 1. Line-tracking mode =====
void runLine() {
  static unsigned long lastRead = 0;
  if (millis() - lastRead < 5) return;  // Read once every 5 ms
  lastRead = millis();
```

`static` lets `lastRead` survive between calls — an ordinary local would reset to zero on entry. The function checks elapsed time and returns without reading a byte if it is too soon. You cannot use `delay(5)` here: four modes and `server.handleClient()` share one loop, so any blocking delay stalls the web page and the other modes. Line tracking runs every 5 ms, following every 100 ms, and avoidance uses 300/100/500 ms steps — all three rhythms coexist because each function checks its own timestamp.

**(5) Avoidance became a state machine so the page stays responsive**

```cpp
    case AV_LEFT:
      if (millis() - avTime >= 300) { // Wait for servo to settle before measuring
        leftDistance = getDistance();
        panAngle = 0;
        myPan.write(panAngle);        // Pan-tilt turns right
        avTime = millis();
        avStep = AV_RIGHT;
      }
      break;
```

Lesson 3's avoidance used a chain of `delay(300)` calls, doing nothing for over a second; this lesson must also serve web requests. Each state here does one thing and returns immediately; time advances the state, and the loop turns hundreds of times in between. `AV_GO` measures the front, `AV_LEFT` waits 300 ms and reads the left, `AV_RIGHT` reads the right, `AV_TURN` recenters and selects a side, and `AV_TURNING` runs for 500 ms — about 1.2 s a lap, split into five pieces.

**(6) Drive commands switch back to manual first**

```cpp
  else {
    // Driving command: switch back to manual first, then execute
    // Order cannot be reversed, setMode includes a stop
    if (carMode != "manual") {
      setMode("manual");
    }
    lastCmdTime = millis();

    if (moveCommand == "forward")       forward(180, 180);
    else if (moveCommand == "backward") back(180, 180);
    else if (moveCommand == "left")     left(180, 180);
    else if (moveCommand == "right")    right(180, 180);
    else if (moveCommand == "stop")     stopMotor();
  }
```

On a line-following run, pressing forward must first leave line mode or `runLine()` will override the manual command on the next iteration. **Switch mode first, then drive**: `setMode()` contains `stopMotor()`, so calling `forward()` first makes the car twitch once and stop. The servo and claw branches are placed ahead of this and work in any mode, so you can pan or open the jaws while avoiding or following.

**(7) Two motor APIs coexist for a reason**

```cpp
// Only write PWM, do not handle direction
// Parameters are left/right wheels, mapped internally to channels A/B
void setMotor(int leftSpeed, int rightSpeed) {
  ledcWrite(MOTOR_AEN, leftSpeed);    // Channel A: left wheel
  ledcWrite(MOTOR_BEN, rightSpeed);   // Channel B: right wheel
}
```

`setMotor()` writes two PWM values and leaves the direction pins alone, so its arguments must be positive; direction is decided by the `forward()`, `back()`, `left()` and `right()` wrappers. `driveLine()` takes signed speeds and sets direction itself — line following needs one wheel reversed to pivot on the spot, so it must accept negatives. This is not leftover code: the two modes have different needs. Both take left wheel first, so check which function you are calling before editing.


#### **8.4 Parameters:**

| Item | Parameter |
| --- | --- |
| Modes | manual / line / avoid / follow |
| Gripper angles | open 125°, closed 65° |
| Matrix and tracking | share IO8 / IO9, used one at a time by mode |

#### **8.5 Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Left wheel motor | AIN / AEN | IO38 / IO21 |
| Right wheel motor | BIN / BEN | IO40 / IO41 |
| Ultrasonic | Trig / Echo | IO13 / IO12 |
| Dot matrix | CLK / DIN | IO9 / IO8 |
| Line-tracking I2C | SCL / SDA | IO9 / IO8 |
| Pan-tilt servo | Signal | IO42 |
| Gripper servo | Signal | IO11 |

- ⚠️**Note**: The components in the wiring diagram are only there to show the connections; you do not need to take the ultrasonic module's housing apart.

**IO8 / IO9 appear twice** and that is no typo: the dot matrix uses a **"fake I2C"** built from software-timed GPIO, while line tracking uses real hardware I2C. Both claim the same pin pair, and the code switches between them by time-division multiplexing.

![](media/PRO15.png)

#### **8.6 Troubleshooting:**

##### **8.6.1 Experiment: Wi-Fi Multi-Function Car**

**If Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Did you change the credentials?** If `ssid` and `password` at the top of the code are still placeholders when you upload, the connection is guaranteed to fail. Replace them with your router's name and password.

(2) **Nothing at all in the Serial Monitor**: press the board's RESET button and try again; the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing but no IP appears**: Wi-Fi connection failed. The router must be **2.4 GHz** — the board does not support 5 GHz. If you have no 2.4 GHz band, use a phone hotspot (hotspots default to 2.4 GHz).

(4) **You have an IP but the page will not open**: include `http://` in the address and use the IP printed in the Serial Monitor; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Subnet matches but still no page**: log in to the router and turn off **AP isolation**; with it enabled, devices on the same Wi-Fi cannot reach each other.

(6) A blank dot matrix in line-tracking mode is normal — it is switched off on purpose to free IO8 / IO9 for the sensor, not a fault. Switch back to manual and it lights up again by itself.

(7) If the car does not move in line-tracking mode and there is no serial error, first check that the 4-pin tracking connector is seated firmly, then check that the car is not sitting off the line (with all five sensors at 0 and no direction history, the code stops the car).
