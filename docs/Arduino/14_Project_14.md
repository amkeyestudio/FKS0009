### Project 14: Wi-Fi Car Control

#### **1. Introduction:**

![](media/intro_14.jpg)

Use the phone as a remote — this time to drive the car. A direction pad on the page: hold a key and the car goes, release and it stops. Wi-Fi has no directionality, so it works through a wall or from behind the car; the price is a variable delay, so the same 1.5 s stop-if-silent rule applies.


#### **2. Parts List:**
Parts used in this lesson:

| DRV8835 motor expansion board ×1 | Mini tracked tank robot bottom assembly ×1 |
| :---: | :---: |
| ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| ESP32-S3 development board ×1 | 2.4 GHz wireless router or phone hotspot ×1 |
| ![](../media/kit_03.png) | ![](media/wifi.png) |
> ⚠️ **All parts were installed back in Chapter 2; this table is for reference only — there is nothing to take apart. The wiring notes below only show how the connections are made, for reference; no assembly or disassembly is required. For the complete parts list, see 1.4 Kit Parts List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Web page port | 80 |
| Straight travel speed | 180 |
| Spot turn speed | 180 |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN (direction) | IO38 |
| Left wheel AEN (speed) | IO21 |
| Right wheel BIN (direction) | IO40 |
| Right wheel BEN (speed) | IO41 |

This lesson wires no sensors, only the motors. Wi-Fi is built into the chip.

![](media/PRO14.png)

#### **5. Flowchart:**

Between a finger touching the screen and the wheels turning, the signal passes through three layers — browser, router and board:

![](media/wifi_car_flow.png)

#### **6. Test Code:**
> **Before uploading, change one thing**: replace `WIFI_SSID` and `WIFI_PASS` below with your own Wi-Fi name and password — otherwise it won't connect.
>
> Two more conditions must hold at the same time: the Wi-Fi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

> **This project has two files**: `14_WiFi_Car_Control.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails.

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
// Channel A drives the left wheel, channel B the right wheel, as in Lesson 7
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

#### **7. Code Explanation:**
**(1) One endpoint for five actions**

```cpp
  server.on("/cmd", []() {
    String d = server.arg("d");
    runCmd(d);
    server.send(200, "text/plain", "ok");
  });
```

- One path `/cmd` for all actions; parameter `d` distinguishes them: `f` forward, `b` backward, `l` left, `r` right, `s` stop (undefined letters also stop).
- Project 13 used one path per feature (`/pan`, `/distance`); here many actions of a line or two each make a single entry point simpler.

**(2) One line on the web side**

```javascript
function go(d){
  fetch('/cmd?d='+d).catch(e=>{});
}
```

- `fetch` sends GET with parameters appended to the URL; `.catch(e=>{})` swallows errors (lost connection or board reboot) — without it the console turns red but the car keeps doing whatever it was doing.
- The request is asynchronous (`fetch` doesn't wait for a response), so holding a button doesn't stutter waiting for the previous one.
- GET over POST: parameters sit in the URL and one line of `server.arg()` retrieves them, no request-body parsing; the cost is parameters in history and logs — control commands aren't sensitive, so GET is the easy choice.

**(3) Refresh `lastCmdTime` before branches**

```cpp
void runCmd(String d) {
  lastCmdTime = millis();   // Refresh the timeout timer

  if (d == "f") {
```

- The line sits before the first `if`, not inside branches: **any** `d` counts as "car still reachable", including stop and undefined letters.
- Inside a branch, `s` wouldn't refresh the timer and the 1.5 s timeout would call `stopCar()` again — same result, muddled meaning.
- Opposite of Project 11's IR car: there only **known keys** refreshed the timer (a number key is an accidental touch); here the buttons are fixed, so any request means the phone is still connected.

**(4) The `if` chain for five actions**

```cpp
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
```

- Four directions each get a branch, chained with `else if`.
- `d` is a `String`, so compare with `"f"` (double quotes), not `'f'` — single quotes cause a C++ type mismatch.

**(5) `s` falls into `else`**

```cpp
  } else {
    Serial.println("Stop");
    stopCar();
  }
```

- No `if (d == "s")` branch: every button sends `s` on `onpointerup` (release), which falls through to the final `else` and stops.
- Any mistyped letter also stops — **the default fails safe**.

**(6) `loop()`: same two tasks as IR lesson**

```cpp
void loop() {
  server.handleClient();  // Must be called continuously

  // Stop on timeout
  if (millis() - lastCmdTime > STOP_AFTER) {
    stopCar();
  }
}
```

- First handles network requests, second checks the timeout; two sibling `if`s; `STOP_AFTER` = 1500 ms as in the IR lesson.
- Timeout matters more than with IR: leaving Wi-Fi coverage, locking the screen or backgrounding the browser stops `fetch`, and the car only sees "no more `/cmd` requests" — after 1.5 s it stops instead of driving into a wall.
- Normal release sends `s` and stops at once; the timeout is link-loss protection for that 1.5 s window while the car is still moving — a prime rear-end moment, so keep the phone connected while testing.
- On a phone, long press triggers the browser's "select text / copy" menu and a page-scroll gesture; `touch-action:none` disables those so `onpointerdown` keeps the command active, and the two `user-select:none` rules stop a long press from selecting the button label.

#### **8. Expected Behavior:**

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

#### **9. Troubleshooting:**

**If Wi-Fi won't connect or the page won't open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you flash, it will never connect; replace them with your router's name and password.

(2) **Nothing at all on serial?** Press the RESET button on the board and try again — the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing on serial, no IP?** Wi-Fi connection failed. The router must be **2.4 GHz**; the board doesn't support 5 GHz. If you have no 2.4 G network, turn on a phone hotspot (hotspots default to 2.4 G).

(4) **Got an IP but the page won't open?** The address must include `http://`, and the IP must be the one printed on serial; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Same subnet but still won't open?** Log in to the router settings and turn off **AP isolation**; when it's enabled, devices on the same Wi-Fi can't reach one another.

(6) The car moves in jerks, usually because the router signal is weak or the 2.4 G channel is crowded. Move the phone and car closer together, or log in to the router and switch channels (1, 6 and 11 don't overlap). If one wheel is noticeably slower when turning, check the battery voltage first — the Wi-Fi transmitter can draw 300 mA in bursts, and a low battery sags under that load, dragging the PWM output down with it.
