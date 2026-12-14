### Project 13: Wi-Fi Connection and Remote Control

#### **1. Introduction:**

![](media/intro_13.jpg)

The web page in Project 12 could only push text onto the dot matrix. This time the page reaches out and actually moves hardware: three buttons on the phone turn the pan-tilt, a fourth takes a distance reading, and the value comes straight back to the page — no more squinting at the serial port. The car never drives in this lesson; only the pan-tilt and the ultrasonic module obey the page.


#### **2. Parts List:**
Parts used in this lesson:

| 9G servo (180°, with cross horn) ×1 | Ultrasonic module ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_05.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 2.4 GHz wireless router or phone hotspot ×1 |  |
| ![](../media/kit_03.png) |![](media/wifi.png)  |  |

**⚠️The pan-tilt and ultrasonic module were installed back in Chapter 2; this table is for reference only — there is nothing to take apart. The wiring notes below only show how the connections are made, for reference; no assembly or disassembly is required. For the complete parts list, see 1.4 Kit Parts List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Wi-Fi mode | Station (STA), 2.4 GHz only |
| Web page port | 80 |
| Pan-tilt signal pin | IO42 |
| Pan-tilt range | 0°–180° (0° points right, 180° points left) |
| Ultrasonic Trig / Echo | IO13 / IO12 |
| Distance-measurement timeout | 25 ms |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| Pan-tilt servo signal | IO42 |
| Ultrasonic Trig | IO13 |
| Ultrasonic Echo | IO12 |

> **Note**: The components in the wiring diagram are for illustration only; you do not need to disassemble the ultrasonic module's housing when wiring.

![](media/PRO13.png)

#### **5. Flowchart:**

When a web request comes in, `server.handleClient()` looks up the matching callback by URL, runs it and returns:

![](media/wifi_web_flow.png)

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

:::{admonition} Note
:class: note
**Before uploading, change one thing**: replace `WIFI_SSID` and `WIFI_PASS` below with your own Wi-Fi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the Wi-Fi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `13_WiFi_Connection.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails.
:::
#### **7. Code Explanation:**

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

`server.arg("angle")` is converted with `toInt()`, and `constrain()` is essential — anyone can edit the address bar to `?angle=500`, which drives the servo into its mechanical stop and makes the gears click. Clamping makes every input a legal angle. The callback returns plain text because it is called by JavaScript, not rendered as a page. `panAngle` is only written here; lessons 14 and 15 will read it to know where the pan points.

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

This line listens on port 80, looks up the route and calls the callback. It must run every iteration: adding `delay(1000)` would freeze the page for a second. Lessons 14 and 15 add motor control and state machines around it, but `handleClient()` always comes first.

#### **8. Expected Behavior:**

After power-on the serial port prints: `Board IP: 172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_13.png)

With that address opened on the phone, the page shows:

| Action | Result |
| --- | --- |
| Tap **Left 180°** | Pan-tilt turns left and the angle on the page becomes 180 |
| Tap **Center 90°** | Pan-tilt returns to straight ahead |
| Tap **Right 0°** | Pan-tilt turns right |
| Tap **Measure distance** | The value changes from `--` to the current distance (cm) |

![](media/A13.gif)

**Screenshot of the web page:**

![](media/A13-1.jpg)

#### **9. Troubleshooting:**

**If Wi-Fi won't connect or the page won't open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you flash, it will never connect; replace them with your router's name and password.

(2) **Nothing at all on serial?** Press the RESET button on the board and try again — the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing on serial, no IP?** Wi-Fi connection failed. The router must be **2.4 GHz**; the board doesn't support 5 GHz. If you have no 2.4 G network, turn on a phone hotspot (hotspots default to 2.4 G).

(4) **Got an IP but the page won't open?** The address must include `http://`, and the IP must be the one printed on serial; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Same subnet but still won't open?** Log in to the router settings and turn off **AP isolation**; when it's enabled, devices on the same Wi-Fi can't reach one another.

(6) The page opens but the buttons do nothing: open the browser's developer tools and look at the Network tab. If a request stays pending, something is blocking `loop()`; if it returns 404, the path in `server.on()` doesn't match the `fetch` address in the page (check whether there's a leading slash).
