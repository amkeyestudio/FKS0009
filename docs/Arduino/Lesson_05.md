### Lesson 5: Servo & Remote Control

#### **5.1 Introduction:**

![](media/intro_08.jpg)

The car can turn its head now. The palm-sized servo is its neck, with the ultrasonic module mounted on top — swing it and the car looks in a new direction. Experiment 1 sweeps the neck from 0° to 180° and back; Experiment 2 adds the ultrasonic module and a phone web page, so a tap makes the car look around and report distances.

#### **5.2 Parts List:**

Parts used in this lesson:

| 9G servo (180°, with cross arm) ×1 | Ultrasonic module ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_05.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 2.4 GHz router or phone hotspot ×1 |  |
| ![](../media/kit_03.png) | ![](media/wifi.png) |  |

**⚠️The servo, pan-tilt and ultrasonic module were installed in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. Experiment 2 also needs a 2.4 GHz Wi-Fi hotspot. For the complete kit, see the parts list in Section 1.4.**

#### **5.3 Principle:**

![](media/principle_05_servo.svg)

A servo is a closed-loop positioning device rather than a plain motor: give it a pulse width and it turns to the matching angle and stays there. Closed loop means it senses and holds its own position — the development board never has to read the angle back.

##### **5.3.1 PWM input**

The control signal is a 50 Hz PWM with a 20 ms period. The high-level width sets the target angle: 0.5 ms for 0°, 1.5 ms for 90°, 2.5 ms for 180°, approximately linear across the travel. Equivalently, 1 ms gives 45° and 2 ms gives 135°.

#### **5.4 Experiment 1: Servo Control**

In the obstacle-avoidance lesson the car turned its head left and right to take a look — that turn was the work of this small servo, with the ultrasonic module mounted on a pan-tilt bracket so the sensor sweeps along with it. This lesson sweeps it on its own from 0° to 180° and back, so you can see how the angle matches the pulse width.

##### **5.4.1 Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Snaps to 0° (facing right), settles after a slight jitter |
| 0° → 180° | Sweeps in about 2.7 s, the ultrasonic module moving from right to left |
| At 180° | Pauses for 0.5 s |
| 180° → 0° | Sweeps back in the same 2.7 s |
| Loop | Repeats continuously |

![](media/A8.gif)

##### **5.4.2 Test Code:**

```cpp
#include <ESP32Servo.h>

const int PAN_SERVO_PIN = 42; // Pan-tilt servo signal
const int STEP_DELAY    = 15; // Delay per degree (ms); smaller is faster

Servo panServo;

void setup() {
  Serial.begin(115200);

  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 50 Hz, pulse width 500~2500 µs
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);

  // Return to zero
  panServo.write(0);
  Serial.println("Pan-tilt servo started, sweeping back and forth between 0° and 180°...");
  delay(1000);
}

void loop() {
  // 0° → 180°
  for (int pos = 0; pos <= 180; pos += 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 180° → 0°
  for (int pos = 180; pos >= 0; pos -= 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

##### **5.4.3 Code Explanation:**

**(1) Reserve four timers for the servo library**

```cpp
  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
```

ESP32 PWM comes from hardware timers. `allocateTimer()` reserves them before `attach()` — without it, `attach()` may fail silently and the servo sits still. This sketch reserves four timers (0–3), following the ESP32Servo library's recommended setup.

**(2) 50 Hz and 500-2500 microseconds**

```cpp
  // 50 Hz, pulse width 500~2500 µs
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);
```

50 Hz is the standard 20 ms servo period; the two numbers in `attach()` are minimum and maximum pulse widths in microseconds — 0 degrees is 500 and 180 degrees is 2500, with linear interpolation between. They depend on the model: a 9G servo hitting its mechanical stop clicks, so narrow the range to 600/2400.

**(3) Home the servo at power-on**

```cpp
  // Return to zero
  panServo.write(0);
  Serial.println("Pan-tilt servo started, sweeping back and forth between 0° and 180°...");
  delay(1000);
```

`write(0)` sets a known starting point; without it, the servo stays wherever it was when powered down. `write()` sets a target and returns immediately — the servo turns on its own, so add a delay after large jumps. `write(90)` is only the pulse midpoint; whether that is straight ahead depends on how the horn was fitted. Re-center mechanically instead of fudging the angle, or Lesson 3's left and right readings stay biased.

**(4) Sweep one degree at a time**

```cpp
  // 0° → 180°
  for (int pos = 0; pos <= 180; pos += 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

A direct `write(180)` makes the servo rush to the target and the pan, loaded with the ultrasonic module, shakes the bracket. One degree per step with 15 ms between commands takes about 2.7 s and looks steady. Below 10 ms the servo cannot keep up and judders — the delay changes how often you command it, not the motor's real speed. The half-second pauses at each end let the last step finish and the shaking settle; the return sweep is symmetric.

#### **5.5 Experiment 2: Wi-Fi Connection and Remote Control**

![](media/intro_13.jpg)

The web page in Lesson 1 could only push text onto the dot matrix. This time the page reaches out and actually moves hardware: three buttons on the phone turn the pan-tilt, a fourth takes a distance reading, and the value comes straight back to the page — no more squinting at the serial port. The car never drives in this lesson; only the pan-tilt and the ultrasonic module obey the page.

##### **5.5.1 Expected Behavior:**

After power-on the serial port prints: `Board IP: 172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_13.png)

With that address opened on the phone, the page shows:

| Action | Result |
| --- | --- |
| Tap **Left 180°** | pan-tilt turns left and the angle on the page becomes 180 |
| Tap **Center 90°** | pan-tilt returns to straight ahead |
| Tap **Right 0°** | pan-tilt turns right |
| Tap **Measure distance** | The value changes from `--` to the current distance (cm) |

![](media/A13.gif)

**Screenshot of the web page:**

![](media/A13-1.jpg)

##### **5.5.2 Test Code:**

:::{admonition} Note
:class: note
**Before uploading, change one thing**: replace `WIFI_SSID` and `WIFI_PASS` at the top of the code with your own Wi-Fi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the Wi-Fi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `02_WiFi_Connection.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails.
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

// ===== Pins =====
// Pan-tilt servo; mounted so 0° points right and 180° points left
#define PAN_SERVO_PIN 42  // Pan-tilt servo

const int trigPin = 13;  // Ultrasonic trigger
const int echoPin = 12;  // Ultrasonic echo

WebServer server(80);  // Web server on port 80
Servo panServo;
int panAngle = 90;     // Current pan-tilt angle, centers on power on

// This lesson uses only the servo and ultrasonic module, no motors

void setup() {
  Serial.begin(115200);
  delay(500);

  // Ultrasonic
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Pan-tilt servo
  ESP32PWM::allocateTimer(0);
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);
  panServo.write(90);

  // Station mode connects to the router
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // Block until connected successfully
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");
  Serial.print("Board IP: ");
  Serial.println(WiFi.localIP());   // Open this address in a phone browser

  // Web page routes
  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });

  server.on("/pan", []() {
    int a = server.arg("angle").toInt();
    a = constrain(a, 0, 180);   // Limit to 0-180
    panAngle = a;
    panServo.write(a);
    server.send(200, "text/plain", String(a));  // Return the current angle
  });

  server.on("/distance", []() {
    server.send(200, "text/plain", String(getDistance()));
  });

  server.begin();
  Serial.println("Web server started, open the above IP in a phone browser");
}

void loop() {
  server.handleClient();  // Must be called continuously
}

// Distance measurement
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
    distance = 0;
  }
  return distance;
}
```

##### **5.5.3 Flowchart:**

When a web request comes in, `server.handleClient()` looks up the matching callback by URL, runs it and returns:

![](media/wifi_web_flow.png)

##### **5.5.4 Code Explanation:**

**(1) Home page: serve from Flash and declare the charset**

```cpp
  // Web page routes
  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });
```

`server.on()` only registers a route; the callback runs from `handleClient()` in `loop()`. The `_P` in `send_P()` means the HTML is read from Flash as it is sent instead of being copied into RAM. Use status 200 and keep `charset=utf-8` — without it Chinese characters render as boxes.

**(2) `/pan`: the URL can break the servo**

```cpp
  server.on("/pan", []() {
    int a = server.arg("angle").toInt();
    a = constrain(a, 0, 180);   // Limit to 0-180
    panAngle = a;
    panServo.write(a);
    server.send(200, "text/plain", String(a));  // Return the current angle
  });
```

`server.arg("angle")` is converted with `toInt()`, and `constrain()` is essential — anyone can edit the address bar to `?angle=500`. In ESP32Servo a value above 200 is read as a pulse width in microseconds, so 500 means roughly 0° rather than a bad angle; without `constrain()` the servo would be sent far outside its travel. Clamping makes every input a legal angle. The callback returns plain text because it is called by JavaScript, not rendered as a page. `panAngle` is only written here; Lesson 8 will read it to know where the pan points.

**Why a single `write(a)` is fine on the web page.** Experiment 1 sweeps the pan-tilt one degree at a time on its own, with no person watching, so the slow steps let you see the motion and keep the bracket from shaking. Here the angle comes from a click: a person is looking at the page, presses a button once, and expects the servo to reach that angle promptly. A single `write(a)` sets the target and returns immediately while the servo moves by itself, which is exactly the response a button needs. The 15 ms per-degree delay is deliberately not added to the web callback — inserting a sweep there would block `server.handleClient()` for the whole sweep and freeze the page. If the bracket shakes after a jump, the cause is mechanical: a loose horn or an angle past the travel limit, not the missing delay.

**(3) The third argument to pulseIn() is the key change**

```cpp
  // 25 ms timeout to avoid blocking when there is no echo
  duration = pulseIn(echoPin, HIGH, 25000);
  distance = duration * 0.034 / 2;

  if (distance < 2 || distance > 300) {
    distance = 0;
  }
  return distance;
```

Lesson 3 used the two-argument form with a one-second default timeout; the 25 ms limit here is the critical fix. With no echo, the long version blocks for a full second and `handleClient()` never runs, so the page freezes. 25 ms covers a 300 cm round trip (about 17.5 ms); on timeout it returns 0 and the main loop continues at once. The cost is that targets beyond 4 m are invisible, which is out of range anyway.

**(4) loop() is one line; do not add delays**

```cpp
void loop() {
  server.handleClient();  // Must be called continuously
}
```

This line listens on port 80, looks up the route and calls the callback. It must run every iteration: adding `delay(1000)` would freeze the page for a second. Lesson 8 adds motor control and state machines around it, but `handleClient()` always comes first.

#### **5.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Model | 9G micro servo, 180° travel |
| Signal pin | IO42 |
| Control signal | 50 Hz (20 ms), 500–2500 µs: 500 µs ≈ 0°, 1500 µs ≈ 90°, 2500 µs ≈ 180° |
| Pan range | 0°–180° (0° points right, 180° left) |
| Ultrasonic Trig / Echo | IO13 / IO12 |
| Wi-Fi mode | STA, 2.4 GHz only |

#### **5.7 Wiring:**

Shared servo wiring for both experiments:

| Servo wire | Color (typical) | Connects to |
| --- | --- | --- |
| Signal | orange / yellow | IO42 |
| Power | red | 5V |
| Ground | brown / black | GND |

Experiment 2 also connects the ultrasonic module:

| Signal | Development board GPIO |
| --- | :---: |
| Ultrasonic Trig | IO13 |
| Ultrasonic Echo | IO12 |

- ⚠️**Note**: the components in the wiring diagrams only illustrate the connections; you do not need to open the ultrasonic module's housing.

![](media/7201.png)

![](media/PRO8.png)

#### **5.8 Troubleshooting:**

##### **5.8.1 Experiment: Servo Control**

(1) The servo doesn't move at all at power-on: first check that the signal wire is on IO42. Wrong pin or no connection means no PWM, so no movement. If the Serial Monitor keeps restarting too, `allocateTimer()` is most likely missing — make sure the timer reservations run before `attach()`.

(2) It moves in jerks: `STEP_DELAY` is too small and the servo can't keep up. Set it to at least 15 ms; below 10 ms it will stutter.

(3) It turns back after only half the sweep: a loop condition is wrong. If the 180 in `for (int pos = 0; pos <= 180; pos += 1)` was changed to 90, you only get half a sweep.

(4) It buzzes continuously at either end: it's stalled against a mechanical stop. Current can exceed 700 mA and drag down the whole car's 5V. Change the 500/2500 in `attach()` to 600/2400 and try again.

##### **5.8.2 Experiment: Wi-Fi Connection and Remote Control**

**If Wi-Fi won't connect or the page won't open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you flash, it will never connect; replace them with your router's name and password.

(2) **Nothing at all on serial?** Press the RESET button on the board and try again — the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing on serial, no IP?** Wi-Fi connection failed. The router must be **2.4 GHz**; the board doesn't support 5 GHz. If you have no 2.4 G network, turn on a phone hotspot (hotspots default to 2.4 G).

(4) **Got an IP but the page won't open?** The address must include `http://`, and the IP must be the one printed on serial; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Same subnet but still won't open?** Log in to the router settings and turn off **AP isolation**; when it's enabled, devices on the same Wi-Fi can't reach one another.

(6) The page opens but the buttons do nothing: open the browser's developer tools and look at the Network tab. If a request stays pending, something is blocking `loop()`; if it returns 404, the path in `server.on()` doesn't match the `fetch` address in the page (check whether there's a leading slash).
