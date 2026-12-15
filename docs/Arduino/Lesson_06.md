### Lesson 6: Gripper & Football Match

#### **6.1 Introduction:**

![](media/intro_09.jpg)

Driving around is only half the fun — the car should be able to grab things. The 3D-printed gripper at the front opens to 125° and closes to 65°. Experiment 1 works the jaws open and shut to get a feel for them; Experiment 2 plays a real match: drive from a web page, keep score on screen, and the dot matrix grins when you score.

#### **6.2 Experiment 1: Gripper Control and Grabbing**



There's a gripper on the front of the car: two 3D-printed fingers driven by a 9G servo, with only two poses — closed at 65°, open at 125° — and the object grabbing and ball kicking later on both rely on those two angles. Run it open and closed a few times with nothing in the jaws, see what opening each angle gives, then try holding something.



##### **6.2.1 Expected Behavior:**


| Stage | Behavior |
| --- | --- |
| At power-on | Closes to 65°, fingers fully together |
| 65° → 125° | Opens in about 0.9 s |
| At 125° | Pauses for 0.5 s |
| 125° → 65° | Closes in about 0.9 s |
| Loop | Repeats continuously |

Note: at power-on Experiment 1 closes the jaws to 65°, while Experiment 2 opens them to `CLAW_OPEN`. The two sketches set a different starting pose on purpose; neither indicates a wiring fault.

![](media/A9.gif)


##### **6.2.2 Test Code:**

```cpp
#include <ESP32Servo.h>

const int CLAW_SERVO_PIN = 11; // Gripper servo signal
const int STEP_DELAY     = 15; // Delay per degree (ms), smaller is faster

Servo clawServo;

void setup() {
  Serial.begin(115200);

  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 50 Hz, pulse width 500~2500 µs
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);

  // Start closed at 65°
  clawServo.write(65);
  Serial.println("Gripper servo started, opening and closing repeatedly between 65° and 125°...");
  delay(1000);
}

void loop() {
  // 65° → 125°
  for (int pos = 65; pos <= 125; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 125° → 65°
  for (int pos = 125; pos >= 65; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```


##### **6.2.3 Flowchart:**


The gripper has no branches, just a four-beat loop: open, wait, close, wait. The waits decide whether the movement is easy to see.

![](media/gripper_flow.png)


##### **6.2.4 Code Explanation:**


**(1) Home at 65 degrees, not 0**

```cpp
  // Start closed at 65°
  clawServo.write(65);
```

The mechanism makes 65 degrees the closest the jaws can close; below that they hit a hard stop. Writing 0 keeps the gears pushing against the stop and strips them over time. Do not force the jaws by hand while powered — check the mechanical range with the power off. The timer setup and pulse range are the same as Lesson 5's pan servo; only the pin changes.

**(2) Open slowly so the ball can roll in**

```cpp
  // 65° → 125°
  for (int pos = 65; pos <= 125; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

One degree per step, 15 ms apart, takes about 0.9 s for 60 degrees. The delay is not waiting for the servo to arrive — it moves by itself — it gives the ball time to roll into the claw. A direct `write(125)` snaps the jaws open before the ball is in place; commanding too fast also makes the servo shake.

**(3) Close slowly; grip comes from torque, not angle**

```cpp
  // 125° → 65°
  for (int pos = 125; pos >= 65; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

The return is equally slow so the ball is not flicked out or missed. Gripping force comes from the servo's stall torque, not the commanded angle: writing 65 or 60 gives the same force once the ball is trapped. Pushing the angle lower only strips the gears. The half-second pauses at each end simply make the motion visible.


#### **6.3 Experiment 2: DIY Soccer Competition Car**



One car, one 3D-printed ball and one goal make a match. What you build here is not a car that merely drives but a car that plays: a score on the screen, a smiley on the dot matrix when you score, back to standby three seconds later, and a reset whenever you want to start over.



##### **6.3.1 Expected Behavior:**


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

**Why the web buttons close the jaws directly.** Experiment 1 opens and closes the jaws one degree at a time because a loose ball must have time to roll between the fingers before they trap it. In a match the two actions have different goals. **Carry** only opens the jaws to make a pocket; the ball is lined up afterwards with the direction keys, so the opening needs to be fully open and ready, not paced. **Shoot** must snap the jaws shut to push the ball out toward the goal — closing slowly would cradle the ball and leave it at your feet, and the stored energy of a fast close is what sends it forward. The 15 ms per-degree delay is therefore kept in the gripper demo and left out of the soccer sketch. If the ball veers sideways, aim the nose square at the goal first: the jaws close inward, and an uneven grip on an angled ball pushes it to one side.


##### **6.3.2 Test Code:**

:::{admonition} Note
:class: note
**Change one thing before uploading**: replace `WIFI_SSID` and `WIFI_PASS` at the top of the code with your own Wi-Fi name and password, or the connection will fail.

Two more conditions must both hold: the Wi-Fi must be **2.4 GHz** (the board does not support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser cannot open the board's IP address.

**This lesson's project has two files**: `Soccer_Robot.ino` and `webpage.h`. All the web page HTML lives in `webpage.h`; the `.ino` holds only the Arduino logic. Put both files in the same folder — compilation fails if either is missing.
:::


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
// Channel A drives the left wheel, channel B drives the right wheel (channel A = left, channel B = right)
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

##### **6.3.3 Flowchart:**


The page sends a command, the board executes it, then reports the score and expression back to the page — the three together form a closed loop:

![](media/soccer_flow.png)


##### **6.3.4 Code Explanation:**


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


#### **6.4 Parts List:**

Parts used in this lesson:

| Large mechanical gripper (semi-assembled) ×1 | 9G servo (180°, with cross arm) ×1 | 3D-printed football (31.25 mm) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_13.png) | ![](../media/kit_27.png) |
| Gripper launch sleeves (left and right) ×1 | 8×16 LED dot matrix ×1 | DRV8835 motor expansion board ×1 |
| ![](../media/kit_07.png) | ![](../media/kit_06.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 2.4 GHz router or phone hotspot ×1 |  |
| ![](../media/kit_03.png) | ![](media/wifi.png) |  |

**⚠️The gripper and related parts were installed in Chapter 2; the football is supplied in the kit, not installed. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. Experiment 2 also needs a 2.4 GHz Wi-Fi hotspot. For the complete kit, see the parts list in Section 1.4.**

#### **6.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Signal pin | IO11 |
| Control signal | 50 Hz, 500–2500 µs |
| Closed / open angle | 65° / 125° |
| Score API | `/score` returns **score,state** |
| Dot matrix | CLK = IO9, DIN = IO8 |

#### **6.6 Wiring:**

Shared gripper wiring for both experiments:

| Servo wire | Colour (typical) | Connects to |
| --- | --- | --- |
| Signal | orange / yellow | IO11 |
| Power | red | 5V |
| Ground | brown / black | GND |

Experiment 2 also connects the wheel motors and the dot matrix:

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Left wheel AIN / AEN | direction / speed | IO38 / IO21 |
| Right wheel BIN / BEN | direction / speed | IO40 / IO41 |
| Dot matrix | CLK / DIN | IO9 / IO8 |

![](media/7201.png)

![](media/PRO9.png)

![](media/PRO16.png)

**Gripper assembly steps (Experiment 2)**
![](media/IMG_9130.jpg)

![](media/IMG_9130-2.jpg)

![](media/IMG_9130-3.jpg)

#### **6.7 Troubleshooting:**

##### **6.7.1 Experiment: Gripper Control and Grabbing**

(1) The fingers don't move at all at power-on: first check that the gripper servo's signal wire is on IO11 — wrong pin or no connection and nothing moves. If the Serial Monitor restarts too, `allocateTimer()` is missing and the timers have been taken over by the motor PWM.

(2) The opening isn't wide enough to cup the object: raise the open angle from 125, say to 135 — a wider opening is easier to catch something with; above 150 the two fingers reach the open limit and the servo strains. The grip angle of 65 is already at the mechanical limit: if the hold is weak, the servo lacks torque rather than the angle being too large, and pushing it lower only heats the servo and risks stripped gears.

(3) The jaws snap shut with a **pop** and the ball flies away: the degree-by-degree sweep was replaced by a direct `write(65)`. That 0.9-second interval is what gives the ball time to roll into the fingers, so don't set `STEP_DELAY` to 0.

(4) The fingers buzz at a certain angle: they're stalled. Cut the power and move them by hand to check the mechanical travel, then pull 65 or 125 back a few degrees.

##### **6.7.2 Experiment: DIY Soccer Competition Car**

**Wi-Fi checks (this sketch uses the same network setup as the earlier Wi-Fi lessons):** make sure `WIFI_SSID` and `WIFI_PASS` at the top of the code were replaced before uploading; press RESET if the Serial Monitor prints nothing; use a **2.4 GHz** network, since the board does not support 5 GHz; open the address printed in the Serial Monitor with `http://` included, from a phone on the same network and the same subnet; and turn off **AP isolation** in the router if the IP responds but the page will not load.

**Soccer-specific checks:**

(1) **The car drives backward when you press a direction key**: the motor cables are swapped. Check the wiring table: channel A (pins 38/21) drives the left wheel and channel B (pins 40/41) the right wheel. Swapping the two 2P motor plugs fixes the direction without changing the code.

(2) **The car does not move at all**: the wheels may be below their starting dead zone. `SPEED_RUN` in the code is the measured speed that actually turns the car; set the speed to that order of magnitude instead of a very small value. Also confirm the battery is fitted, since the holder ships without cells.

(3) **The gripper cannot hold the ball**: check that the jaws open to 125° and close to 65°, and that nothing blocks the fingers. Writing an angle below 65 drives the servo into its mechanical stop — the grip comes from the servo's stall torque, not from a smaller angle, and forcing it lower strips the gears.

(4) **Pressing Goal does not change the score**: the score only increments from the web page's **Goal** button, after the ball has crossed the line. Confirm the button request reaches the board (the dot matrix briefly shows a smiley) and that `score` is not being reset by a stray **Reset** press.

(5) **The dot matrix shows no expression**: check the CLK and DIN wiring against wiring table in Section 6.6, and confirm the board is powered. The display shows standby eyes until a key is pressed, then a smiley for about 3 s after a goal.

(6) If the ball veers sideways when you shoot, the nose is not square to the goal — the gripper closes inward, so uneven force on the two sides pushes the ball to one side. Back up, adjust the angle, and shoot again.
