### Project 16: DIY Soccer Competition Car

#### **1. Introduction:**

![](media/IMG_9128.jpg)

One car, one 3D-printed ball and one goal make a match. What you build here is not a car that merely drives but a car that plays: a score on the screen, a smiley on the dot matrix when you score, back to standby three seconds later, and a reset whenever you want to start over.


#### **2. Parts List:**
Parts used in this lesson:

| Large mechanical gripper (partially assembled) ×1 | 3D-printed soccer ball (31.25 mm diameter) ×1 | 9G servo (180°, with cross horn) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_27.png) | ![](../media/kit_13.png) |
| 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |
| Large gripper launcher sleeve (one left, one right) ×1 | 2.4 GHz Wi-Fi router or phone hotspot ×1 |  |
| ![](../media/kit_07.png) | ![](media/wifi.png) |  |

**⚠️All parts were assembled in Chapter 2; this table is only for reference and nothing needs to be taken apart. The wiring notes below only show how the connections are made, also for reference — no disassembly is needed. For the full parts list, see 1.4 Kit Contents.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Driving speed | 180 |
| Spin-in-place speed | 180 |
| Gripper open | 125° (hold the ball) |
| Gripper closed | 65° (shoot) |
| Command timeout | 1500 ms |
| Celebration duration | 3 s |
| Score endpoint | `/score` returns **score,status** |
| Web page polling | Once every 1 s |

#### **4. Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Left wheel AIN / AEN | Direction / speed | IO38 / IO21 |
| Right wheel BIN / BEN | Direction / speed | IO40 / IO41 |
| Gripper servo | Signal | IO11 |
| Dot matrix | CLK / DIN | IO9 / IO8 |


![](media/PRO16.png)

**Mechanical gripper installation steps**
![](media/IMG_9130.jpg)

![](media/IMG_9130-2.jpg)

![](media/IMG_9130-3.jpg)

#### **5. Flowchart:**

The page sends a command, the board executes it, then reports the score and expression back to the page — the three together form a closed loop:

![](media/soccer_flow.png)

#### **6. Test Code:**

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "webpage.h"  // Web page content

// ===== Wi-Fi =====
// Only 2.4 GHz is supported
const char* WIFI_SSID = "Your WiFi name";
const char* WIFI_PASS = "Your WiFi password";

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Gripper servo =====
#define CLAW_SERVO_PIN 11  // Gripper servo, same as Lesson 9

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Speed =====
#define SPEED_RUN   180  // Driving speed
#define SPEED_TURN  180  // Spot-turn speed

// ===== Gripper angles =====
#define CLAW_OPEN   125  // Open
#define CLAW_CLOSE   65  // Closed

// ===== Timeout protection =====
#define STOP_AFTER 1500  // Auto-stop on command timeout (ms)

// ===== Expression numbers =====
#define FACE_EYES  0  // Standby: eyes
#define FACE_SMILE 1  // Goal scored: smiley

// 16 bytes correspond to 16 columns, each byte's 8 bits correspond to 8 rows in one column

// Standby: two square eyes
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: goal scored
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

WebServer server(80);  // Web server
Servo clawServo;       // Gripper servo

int score = 0;                      // Current score
unsigned long lastCmdTime = 0;      // Time of the last command
unsigned long smileUntil = 0;       // Time when the smile ends
int curFace = -1;                   // Current expression, -1 means not shown

void setup() {
  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  showFace(FACE_EYES);  // Show standby expression on power on

  // Motor pins
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();

  // Gripper: 50 Hz, pulse width 500-2500 µs
  ESP32PWM::allocateTimer(0);
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);
  clawServo.write(CLAW_OPEN);  // Open on power on
  delay(300);

  // Connect to Wi-Fi
  Serial.begin(115200);
  delay(300);
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Block until connected
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("Board IP: ");
  Serial.println(WiFi.localIP());  // Open this address in a phone browser

  // Home page
  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });

  // Command endpoint, d is the action name
  server.on("/cmd", []() {
    String d = server.arg("d");
    server.send(200, "text/plain", runCmd(d));  // Return "score,status" for direct use by the web page
  });

  // Score query, polled once per second by the web page
  server.on("/score", []() {
    server.send(200, "text/plain", String(score) + "," + faceName());
  });

  server.begin();
  Serial.println("Soccer car ready");
}

void loop() {
  server.handleClient();  // Must be called continuously

  // Stop on timeout
  if (millis() - lastCmdTime > STOP_AFTER) {
    stopCar();
  }

  // Smiley returns to standby after 3 s
  if (smileUntil != 0 && millis() > smileUntil) {
    smileUntil = 0;
    showFace(FACE_EYES);
  }
}

// ===== Command dispatch =====
// Return "score,status" for web page sync
String runCmd(String d) {
  lastCmdTime = millis();  // Refresh the timeout timer

  if (d == "f") {
    goForward(SPEED_RUN);
  } else if (d == "b") {
    goBackward(SPEED_RUN);
  } else if (d == "l") {
    spinLeft(SPEED_TURN);
  } else if (d == "r") {
    spinRight(SPEED_TURN);
  } else if (d == "carry") {
    clawServo.write(CLAW_OPEN);   // Dribbling: open
  } else if (d == "shoot") {
    clawServo.write(CLAW_CLOSE);  // Shooting: close
  } else if (d == "goal") {
    score++;                        // Manual scoring
    celebrate();                    // Play celebration expression
  } else if (d == "reset") {
    score = 0;                      // Reset to zero
  } else {
    stopCar();                      // Stop for all other commands
  }

  return String(score) + "," + faceName();
}

// ===== Gripper usage =====
// Two states correspond to two actions:
//   Open 125°: ball held in the gripper, dribble while moving
//   Closed 65°: gripper arms close and push the ball out, i.e. shoot

// ===== Goal celebration =====
void celebrate() {
  showFace(FACE_SMILE);        // Switch to smiley
  smileUntil = millis() + 3000;  // Restore after 3 s
}

// Current expression name, for the web page to display
String faceName() {
  if (curFace == FACE_SMILE) return "Goal!";
  return "Standby";
}

// ===== Dot matrix display =====
// Only refresh the display when the expression changes
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}

// Write the 16-byte font bitmap into the dot matrix display buffer
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: display buffer start address 0
  IIC_start();
  IIC_send(0xC0);

  // Write 16 columns consecutively
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();

  // 0x8A: display on
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Start condition: falling edge of DIN while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is LOW, sample on rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right to get the next bit
  }
}

// Stop condition: rising edge of DIN while CLK is HIGH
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
// Channel A drives the left wheel, channel B drives the right wheel (same as Lesson 7)
// leftSpeed goes to channel A, rightSpeed goes to channel B
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Left wheel limit
  rightSpeed = constrain(rightSpeed, -255, 255);  // Right wheel limit

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // Pull HIGH: forward rotation
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Pull LOW: reverse rotation
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // Pull HIGH: forward rotation
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Pull LOW: reverse rotation
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }
}

// Basic actions
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: left wheel back, right wheel forward
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: left wheel forward, right wheel back
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle to zero
```

:::{admonition} Note
:class: note
**Change one thing before uploading**: replace `WIFI_SSID` and `WIFI_PASS` below with your own Wi-Fi name and password, or the connection will fail.

Two more conditions must both hold: the Wi-Fi must be **2.4 GHz** (the board does not support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser cannot open the board's IP address.

**This lesson's project has two files**: `16_Soccer_Robot.ino` and `webpage.h`. All the web page HTML lives in `webpage.h`; the `.ino` holds only the Arduino logic. Put both files in the same folder — compilation fails if either is missing.
:::
#### **7. Code Explanation:**

**(1) Two routes: actions and status are separate**

```cpp
  // Command endpoint, d is the action name
  server.on("/cmd", []() {
    String d = server.arg("d");
    server.send(200, "text/plain", runCmd(d));  // Return "score,status" for direct use by the web page
  });

  // Score query, polled once per second by the web page
  server.on("/score", []() {
    server.send(200, "text/plain", String(score) + "," + faceName());
  });
```

`/cmd` accepts actions; `/score` only reports status. The score must live on the board — stored in a web page it would reset on refresh, while on the board every phone sees the same number. Any state that several clients must agree on belongs on the server side.

**(2) One response carries both score and expression**

```cpp
  } else if (d == "carry") {
    clawServo.write(CLAW_OPEN);   // Dribbling: open
  } else if (d == "shoot") {
    clawServo.write(CLAW_CLOSE);  // Shooting: close
  } else if (d == "goal") {
    score++;                        // Manual scoring
    celebrate();                    // Play celebration expression
  } else if (d == "reset") {
    score = 0;                      // Reset to zero
  } else {
    stopCar();                      // Stop for all other commands
  }

  return String(score) + "," + faceName();
}
```

The first two branches are the claw: `carry` opens it to scoop the ball, `shoot` closes it to squeeze the ball out; no PWM goes to the motors — the shot is mechanical. `goal` increments the score and starts the celebration, `reset` clears it. `runCmd()` returns a `String` with score and expression in one response, so the page does not need a second request to ask 'what is the score now'. `lastCmdTime` is refreshed first, so any command counts as 'still connected'.

**(3) showFace() writes the display only when it changes**

```cpp
// ===== Dot matrix display =====
// Only refresh the display when the expression changes
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}
```

One refresh sends 19 bytes with three level changes per bit — over four hundred toggles plus three I2C transactions. With a loop running thousands of times a second, no deduplication means thousands of useless redraws and slower web responses. `curFace` records what is on screen; `-1` means nothing has been drawn yet, so the first call always draws.

**(4) The smile expires by timestamp, not delay**

```cpp
  // Smiley returns to standby after 3 s
  if (smileUntil != 0 && millis() > smileUntil) {
    smileUntil = 0;
    showFace(FACE_EYES);
  }
```

`celebrate()` sets `smileUntil = millis() + 3000` and `loop()` checks it. Using `delay(3000)` would stop `handleClient()` for three seconds, freezing the page and ignoring the teammate's next shot. After expiry, zeroing `smileUntil` marks 'no celebration pending' so it is not checked again. Timeout, request handling and smile expiry are three peer tasks; none blocks the others.

#### **8. Expected Behavior:**

After power-on the serial port prints: `Board IP: 172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_16.png)

| Action | Dot matrix | Web page |
| --- | --- | --- |
| Press a direction key | Unchanged (standby eyes) | Car moves |
| Press **Carry** | Unchanged | Gripper opens, ready to pocket the ball |
| Press **Shoot** | Unchanged | Gripper closes, ball is squeezed out |
| Press **Goal** | Instantly shows a smiley, back to eyes after 3 s | Score +1, displays **Goal!** |
| Press **Reset** | Unchanged | Score returns to 0 |

![](media/A16.gif)

**Screenshot of the web page:**

![](media/A16-1.jpg)

How the match is actually played:

1. **Carry** opens the gripper to pocket the ball.
2. Use the direction keys to bring the ball in front of the goal and line it up.
3. Press **Shoot** to close the gripper and squeeze the ball out.
4. Once the ball crosses the line, press **Goal** to add a point and celebrate on the dot matrix.

#### **9. Troubleshooting:**

**If Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you upload, the connection is guaranteed to fail. Replace them with your router's name and password.

(2) **Nothing at all in the Serial Monitor**: press the board's RESET button and try again; the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing but no IP appears**: Wi-Fi connection failed. The router must be **2.4 GHz** — the board does not support 5 GHz. If you have no 2.4 GHz band, use a phone hotspot (hotspots default to 2.4 GHz).

(4) **You have an IP but the page will not open**: include `http://` in the address and use the IP printed in the Serial Monitor; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Subnet matches but still no page**: log in to the router and turn off **AP isolation**; with it enabled, devices on the same Wi-Fi cannot reach each other.

(6) If the ball veers sideways when you shoot, the nose is not square to the goal — the gripper closes inward, so uneven force on the two sides pushes the ball to one side. Back up, adjust the angle, and shoot again.
