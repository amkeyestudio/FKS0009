### Lesson 2: Motor Drive & Car Control

#### **2.1 Introduction:**

![](media/intro_02.jpg)

So far the car has only glowed — a pretty ornament. From here it moves. A positive speed drives it forward, a negative one backs it up, and zero stops it dead. Experiment 1 tames the motors in code; Experiment 2 moves the remote into a phone web page, so you can drive it from another room.

#### **2.2 Parts List:**

Parts used in this lesson:

| DRV8835 motor expansion board ×1 | Mini tracked tank robot chassis ×1 |
| :---: | :---: |
| ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| 8×16 LED dot matrix ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_03.png) |
| 2.4 GHz router or phone hotspot ×1 |  |
| ![](media/wifi.png) |  |

**⚠️The motors come fitted to the chassis; Chapter 2 only stacks the expansion board onto the development board. The table is for reference only — nothing needs to be removed. Experiment 2 also needs a 2.4 GHz Wi-Fi hotspot. For the complete kit, see the parts list in Section 1.4.**

#### **2.3 Experiment 1: Motor Driving and Speed Control**

Last lesson the car was still just a light-up ornament; this lesson it moves on its own for the first time. Speed is a signed number: positive runs forward, negative runs backward, zero stops; the program runs through four motions, and the last stretch ramps the duty cycle up and down so the car builds speed and eases to a stop.

##### **2.3.1 Expected Behavior:**

After power-on the car stops with a smiley on the display, then enters the loop after 1 second and runs through:

1. Forward for 2 seconds (heart on the dot matrix);
2. Stop for 0.5 seconds (smiley);
3. Backward for 2 seconds (down arrow on the dot matrix);
4. Stop for 0.5 seconds;
5. Spot turn right for 1.5 seconds (left arrow on the dot matrix);
6. Stop for 0.5 seconds;
7. Spot turn left for 1.5 seconds (right arrow on the dot matrix);
8. Stop for 1 second;
9. Speed sweep: duty cycle 0→255→0, the car changes speed smoothly with it and the heart scrolls along;
10. Stop for 2 seconds, then go back to step 1.

The current action is printed to the serial port at the same time (115200). If the car completes a round of **forward — backward — right turn — left turn — speed sweep** with the dot matrix icon changing to match each action, everything is working.

![](media/A2.gif)

![](media/C_02.png)

##### **2.3.2 Test Code:**

```cpp
// ===== Pins =====
// Dot matrix display
#define CLK_Pin 9   // Clock
#define DIN_Pin 8   // Data

// Motor driver
#define MOTOR_AIN 38  // Left motor direction
#define MOTOR_AEN 21  // Left motor speed control
#define MOTOR_BIN 40  // Right motor direction
#define MOTOR_BEN 41  // Right motor speed control

// ===== Speed parameters =====
#define SPEED_RUN  150  // Forward speed, 0~255
#define SPEED_TURN 150  // Spot-turn speed, 0~255

// ===== Dot matrix font bitmaps (16 columns x 8 rows) =====
// Heart: forward
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
  0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
};

// Down arrow: backward
unsigned char arrow_down[] = {
  0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7e, 0xfe,
  0xfe, 0x7e, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
};

// Left arrow: turn left
unsigned char arrow_left[] = {
  0x00, 0x00, 0x00, 0x18, 0x3c, 0x7e, 0xff, 0x18,
  0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x00, 0x00
};

// Right arrow: turn right
unsigned char arrow_right[] = {
  0x00, 0x00, 0x00, 0x18, 0x18, 0x18, 0x18, 0x18,
  0x18, 0xff, 0x7e, 0x3c, 0x18, 0x00, 0x00, 0x00
};

// Smile: stopped/idle, scrolling during speed change
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// ===== Dot matrix driver =====
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(3);
    digitalWrite(DIN_Pin, (send_data & 0x01) ? HIGH : LOW);
    delayMicroseconds(3);
    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(3);
    send_data >>= 1;
  }
}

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

void matrix_display(unsigned char matrix_value[]) {
  IIC_start();
  IIC_send(0x40); // Write data mode, auto-increment address
  IIC_end();
  
  IIC_start();
  IIC_send(0xC0); // Start writing at address 0
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  IIC_start();
  IIC_send(0x8A); // Display on
  IIC_end();
}

// Display the font bitmap shifted left by shift columns
void matrix_display_scroll(unsigned char base_pattern[], int shift) {
  unsigned char scroll_data[16];
  for (int i = 0; i < 16; i++) {
    scroll_data[i] = base_pattern[(i + shift) % 16];
  }
  matrix_display(scroll_data);
}

// ===== Motor driver =====
// Signed speed: forward / reverse / 0 stop
void driveMotors(int rightSpeed, int leftSpeed) {
  rightSpeed  = constrain(rightSpeed,  -255, 255);
  leftSpeed = constrain(leftSpeed, -255, 255);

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

// Each action also refreshes the dot matrix pattern
void goForward(int speed) {
  matrix_display(heart);        // Forward: heart
  driveMotors(speed, speed);
}

void goBackward(int speed) {
  matrix_display(arrow_down);   // Backward: down arrow
  driveMotors(-speed, -speed);
}

void spinRight(int speed) {
  matrix_display(arrow_left);   // Spot turn right, dot matrix shows left arrow
  driveMotors(-speed, speed);
}

void spinLeft(int speed) {
  matrix_display(arrow_right);  // Spot turn left, dot matrix shows right arrow
  driveMotors(speed, -speed);
}

void stopCar() {
  matrix_display(smile);        // Stop: smile
  driveMotors(0, 0);
}

// ===== Initialization =====
void setup() {
  Serial.begin(115200);

  // Clear dot matrix display on power on
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);

  // Direction pins as output, speed pins use PWM
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);

  // Stop and show smile on power on
  stopCar();
  Serial.println("Motor driving experiment starts, action in 1 second");
  delay(1000);
}

// ===== Main loop =====
void loop() {
  // Forward for 2 s
  Serial.println("Forward (show heart)");
  goForward(SPEED_RUN);
  delay(2000);

  stopCar();
  delay(500);

  // Backward for 2 s
  Serial.println("Backward (show down arrow)");
  goBackward(SPEED_RUN);
  delay(2000);

  stopCar();
  delay(500);

  // Spot turn right for 1.5 s
  Serial.println("Spot turn right");
  spinRight(SPEED_TURN);
  delay(1500);

  stopCar();
  delay(500);

  // Spot turn left for 1.5 s
  Serial.println("Spot turn left");
  spinLeft(SPEED_TURN);
  delay(1500);

  stopCar();
  delay(1000);

  // Speed control: duty cycle 0→255→0, dot matrix scrolls along
  int scroll_step = 0;

  Serial.println("Accelerate: duty cycle 0 -> 255");
  for (int duty = 0; duty <= 255; duty += 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }

  Serial.println("Decelerate: duty cycle 255 -> 0");
  for (int duty = 255; duty >= 0; duty -= 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }

  stopCar();
  Serial.println("Stop, next round in 2 seconds");
  delay(2000);
}
```

##### **2.3.3 Flowchart:**

Speed is signed, so a single branch settles the direction pin and the duty cycle together:

![](media/motor_flow.png)

##### **2.3.4 Code Explanation:**

**(1) driveMotors(): the sign sets direction, the absolute value sets PWM**

```cpp
// Signed speed: forward / reverse / 0 stop
void driveMotors(int rightSpeed, int leftSpeed) {
  rightSpeed  = constrain(rightSpeed,  -255, 255);
  leftSpeed = constrain(leftSpeed, -255, 255);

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
```

The parameter order is **right wheel first**, and all the action functions follow it. `constrain()` clamps both speeds to +/-255 so PWM cannot overflow. The `BIN` pin takes direction from the sign, while `ledcWrite()` only accepts 0-255, so the negative branch passes `-rightSpeed`. Passing a negative value straight to `ledcWrite()` turns it into a large unsigned number and the motor runs wild. The left-wheel branch is identical with `AIN`/`AEN`.

**(2) Four actions differ only in their signs**

```cpp
void spinRight(int speed) {
  matrix_display(arrow_left);   // Spot turn right, dot matrix shows left arrow
  driveMotors(-speed, speed);
}

void spinLeft(int speed) {
  matrix_display(arrow_right);  // Spot turn left, dot matrix shows right arrow
  driveMotors(speed, -speed);
}
```

`spinRight()` gives the right wheel a negative speed and the left a positive one: one reverses, one drives forward, and the car pivots right. The panel shows a left arrow because the screen faces the observer: seen head-on, left and right are mirrored, so the icon matches what you see from in front of the car rather than the car's own heading. `goForward()` and `goBackward()` simply give both wheels the same sign. These four functions are the interface used again and again by the avoidance and line-tracking lessons.

**(3) ledcAttach() does not set pin direction**

```cpp
  // Direction pins as output, speed pins use PWM
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
```

1 kHz is the PWM frequency; you may hear a faint whine near the motors, which is normal. Eight bits means 0-255, which is where the +/-255 clamp comes from. All four motor pins need `pinMode(OUTPUT)` before `ledcAttach()` — the latter does not change pin direction, and omitting `pinMode()` leaves the motor still. Moving to 10 bits would mean changing the clamp and every speed constant.

**(4) Speed ramp: ease on, change the picture slowly**

```cpp
  // Speed control: duty cycle 0→255→0, dot matrix scrolls along
  int scroll_step = 0;

  Serial.println("Accelerate: duty cycle 0 -> 255");
  for (int duty = 0; duty <= 255; duty += 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }
```

`duty` rises by 5 every 20 ms and reaches 255 in about a second; the deceleration loop just changes `+= 5` to `-= 5`. `duty % 20 == 0` makes the panel change frame only every 4 steps (duty goes up by 5 each time, so it hits 20 / 40 / 60 ...) — without it, 51 iterations would roll the 16 frames more than three times and look like flicker. The modulo scrolling was explained in lesson 1; here it is simply wrapped in a function.

#### **2.4 Experiment 2: Wi-Fi Car Control**

![](media/intro_14.jpg)

Use the phone as a remote — this time to drive the car. A direction pad on the page: hold a key and the car goes, release and it stops. Wi-Fi has no directionality, so it works through a wall or from behind the car; the price is a variable delay, so a 1.5 s stop-if-silent timer keeps the car safe: with no new command for 1.5 s, the car stops by itself.

##### **2.4.1 Expected Behavior:**

After power-on the serial port prints: `Board IP: 172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_14.png)

The phone page shows a direction pad; hold a button and the car keeps moving, release and it stops immediately.

| Action | Serial | Car |
| --- | --- | --- |
| Press ↑ | Forward | Both wheels rotate forward |
| Press ↓ | Backward | Both wheels rotate in reverse |
| Press ← | Turn left | Spin in place to the left |
| Press → | Turn right | Spin in place to the right |
| Release / press stop | Stop | Stops immediately |
| Force the phone's Wi-Fi off | No output | Stops by itself after 1.5 s |

![](media/A14.gif)

**Screenshot of the web page:**

![](media/A14-1.jpg)

##### **2.4.2 Test Code:**

:::{admonition} Note
:class: note
**Before uploading, change one thing**: replace `WIFI_SSID` and `WIFI_PASS` at the top of the code with your own Wi-Fi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the Wi-Fi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `02_WiFi_Car_Control.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails.
:::

```cpp
#include <WiFi.h>
#include <WebServer.h>
#include "webpage.h"  // Web page content

// ===== Wi-Fi =====
// Only supports 2.4 GHz
const char* WIFI_SSID = "Your WiFi name";
const char* WIFI_PASS = "Your WiFi password";

// ===== Pins =====
#define MOTOR_AIN 38  // Channel A direction
#define MOTOR_AEN 21  // Channel A speed control
#define MOTOR_BIN 40  // Channel B direction
#define MOTOR_BEN 41  // Channel B speed control

// ===== Speed =====
#define SPEED_RUN  180  // Forward
#define SPEED_TURN 180  // Spin in place

// Auto-stop when a command times out (ms)
// Prevents loss of control on packet loss or when the phone screen locks
#define STOP_AFTER 1500

WebServer server(80);
unsigned long lastCmdTime = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();

  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Block until the connection succeeds
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("Board IP: ");
  Serial.println(WiFi.localIP());   // Open this address in a phone browser

  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });

  // Single entry point for web page buttons; d is the direction
  server.on("/cmd", []() {
    String d = server.arg("d");
    runCmd(d);
    server.send(200, "text/plain", "ok");
  });

  server.begin();
  Serial.println("Remote control car is ready");
}

void loop() {
  server.handleClient();  // Must be called continuously

  // Stop on timeout
  if (millis() - lastCmdTime > STOP_AFTER) {
    stopCar();
  }
}

// Command dispatch
void runCmd(String d) {
  lastCmdTime = millis();   // Refresh the timeout timer

  if (d == "f") {
    Serial.println("Forward");
    goForward(SPEED_RUN);
  } else if (d == "b") {
    Serial.println("Backward");
    goBackward(SPEED_RUN);
  } else if (d == "l") {
    Serial.println("Turn left");
    spinLeft(SPEED_TURN);
  } else if (d == "r") {
    Serial.println("Turn right");
    spinRight(SPEED_TURN);
  } else {
    Serial.println("Stop");
    stopCar();
  }
}

// ===== Motor driver =====
// Channel A drives the left wheel, channel B the right wheel (channel A = left, channel B = right)
// If left and right are reversed, swap the two sections below
void driveMotors(int leftSpeed, int rightSpeed) {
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

void goForward(int speed)  { driveMotors(speed, speed); }
void goBackward(int speed) { driveMotors(-speed, -speed); }
void spinLeft(int speed)   { driveMotors(-speed, speed); }
void spinRight(int speed)  { driveMotors(speed, -speed); }
void stopCar()             { driveMotors(0, 0); }
```

##### **2.4.3 Flowchart:**

Between a finger touching the screen and the wheels turning, the signal passes through three layers — browser, router and board:

![](media/wifi_car_flow.png)

##### **2.4.4 Code Explanation:**

**(1) One endpoint for five actions**

```cpp
  // Single entry point for web page buttons; d is the direction
  server.on("/cmd", []() {
    String d = server.arg("d");
    runCmd(d);
    server.send(200, "text/plain", "ok");
  });
```

Instead of one path per direction, everything goes to `/cmd` with parameter `d`: `f` forward, `b` backward, `l` left, `r` right, anything else stop. An earlier Wi-Fi page used one path per feature; here actions are numerous and each is a single line, so one entry point is simpler. The page uses asynchronous `fetch` GET requests and swallows errors, so a dropped network packet never freezes the UI.

**(2) lastCmdTime is refreshed before the branches**

```cpp
// Command dispatch
void runCmd(String d) {
  lastCmdTime = millis();   // Refresh the timeout timer
```

The assignment sits before the first `if`, so any `d` counts as 'the phone is still connected', including stop and unknown letters. With an infrared remote, an unassigned key is a mis-press and should not extend the timeout; here the buttons are fixed, so a request proves the phone is connected.

**(3) Unknown commands fall through to stop**

```cpp
  } else {
    Serial.println("Stop");
    stopCar();
  }
}
```

There is no `if (d == "s")` branch: releasing a button sends `s`, which reaches the final `else` and stops; a mistyped letter does the same, failing safe. `d` is a `String`, so comparisons need double-quoted `"f"` — a single-quoted character is a type error in C++.

**(4) Timeout and the trailing-risk window**

```cpp
void loop() {
  server.handleClient();  // Must be called continuously

  // Stop on timeout
  if (millis() - lastCmdTime > STOP_AFTER) {
    stopCar();
  }
}
```

Two peer tasks: handle web requests, then check the timeout. When the phone leaves Wi-Fi range, locks or switches tabs, `fetch` stops sending and the car only observes 'no more `/cmd` requests'; after 1.5 s it stops, avoiding a run into a wall. A normal release sends `s` and stops immediately; only network failure waits the full 1.5 s, and that window is when collisions happen — do not test with the phone disconnected. On the page, `touch-action:none` disables long-press selection and scroll gestures so the buttons stay held.

#### **2.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Channel A (silkscreen AIN/AEN, left wheel) | Direction IO38, speed IO21 |
| Channel B (silkscreen BIN/BEN, right wheel) | Direction IO40, speed IO41 |
| Speed range | −255 to +255 (negative reverses, 0 stops) |

#### **2.6 Wiring:**

| Motor | Channel (silkscreen) | Direction pin | Speed pin (PWM) |
| --- | :---: | :---: | :---: |
| Left motor (physical left wheel) | Channel A (AIN/AEN) | IO38 | IO21 |
| Right motor (physical right wheel) | Channel B (BIN/BEN) | IO40 | IO41 |

Experiment 2 uses no sensors — only the motors are connected; Wi-Fi is built into the chip.

![](media/Moter_8x16.png)

#### **2.7 Troubleshooting:**

##### **2.7.1 Experiment: Motor Driving and Speed Control**

(1) The wheels buzz but refuse to turn: the speed is too low to clear the startup dead zone. Put `SPEED_RUN` and `SPEED_TURN` in the region of 150 — don't use values in the teens or twenties.

(2) Turning goes the opposite way: don't rush to change the program. First check channels A and B against the left and right wheels using the wiring table in Section 2.6, and confirm that channel A drives the left wheel.

(3) It only turns one way and won't reverse: the direction pins in `driveMotors()` are written according to the sign of the speed — pass 0 or a positive value and the direction pin stays `HIGH`; reversing requires a negative value, which is exactly what `goBackward()` does with `driveMotors(-speed, -speed)`. If your own call forgets the minus sign, the car will only ever go one way.

(4) The car shoots off on power on: you left `stopCar()` out at the end of `setup()`, or didn't set the duty cycle to 0 right after `ledcAttach()`.

##### **2.7.2 Experiment: Wi-Fi Car Control**

**If Wi-Fi won't connect or the page won't open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you flash, it will never connect; replace them with your router's name and password.

(2) **Nothing at all on serial?** Press the RESET button on the board and try again — the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing on serial, no IP?** Wi-Fi connection failed. The router must be **2.4 GHz**; the board doesn't support 5 GHz. If you have no 2.4 G network, turn on a phone hotspot (hotspots default to 2.4 G).

(4) **Got an IP but the page won't open?** The address must include `http://`, and the IP must be the one printed on serial; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Same subnet but still won't open?** Log in to the router settings and turn off **AP isolation**; when it's enabled, devices on the same Wi-Fi can't reach one another.

(6) The car moves in jerks, usually because the router signal is weak or the 2.4 G channel is crowded. Move the phone and car closer together, or log in to the router and switch channels (1, 6 and 11 don't overlap). If one wheel is noticeably slower when turning, check the battery voltage first — the Wi-Fi transmitter can draw 300 mA in bursts, and a low battery sags under that load, dragging the PWM output down with it.
