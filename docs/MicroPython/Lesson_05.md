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

![](media/principle_05_servo.png)

A servo is a closed-loop positioning device rather than a plain motor: give it a pulse width and it turns to the matching angle and stays there. Closed loop means it senses and holds its own position — the development board never has to read the angle back.

##### **5.3.1 PWM input**

The control signal is a 50 Hz PWM with a 20 ms period. The high-level width sets the target angle: 0.5 ms for 0°, 1.5 ms for 90°, 2.5 ms for 180°, approximately linear across the travel.

#### **5.4 Experiment 1: Servo Control**

In the obstacle avoidance of Lesson 3 the car turned its head left and right to take a look — the part doing the turning was this small servo, with the ultrasonic module on a pan-tilt bracket so the sensor swept along with it. This lesson sweeps it on its own from 0° to 180° and back, so you can see how the angle matches the pulse width.

##### **5.4.1 Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Turns to 0° (facing right), stabilizes after a slight jitter |
| 0° → 180° | Swept in about 2.7 s, the ultrasonic module scanning from right to left |
| At 180° | Pauses 0.5 s |
| 180° → 0° | Sweeps back in the same 2.7 s |
| Loop | Repeats continuously |

![](media/A8.gif)

##### **5.4.2 Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

STEP_MS = 15               # Delay for each degree of rotation, smaller is faster

car = MiniTrackedTankRobot()

# This lesson only moves the pan-tilt servo, but the motors and the gripper still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating gripper signal picks up interference from the pan-tilt PWM
car.Motor_init()
car.stop_motor()
car.Claw_init(11)
car.Claw_set_angle(65)

car.Servo_init(42)
car.Servo_set_angle(0)
time.sleep(1)

while True:
    for angle in range(0, 181):        # 0 deg -> 180 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(180, -1, -1):   # 180 deg -> 0 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **5.4.3 Code Explanation:**

**(1) Idle parts still need a fixed level**

```python
# This lesson only moves the pan-tilt servo, but the motors and the gripper still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating gripper signal picks up interference from the pan-tilt PWM
car.Motor_init()
car.stop_motor()
car.Claw_init(11)
car.Claw_set_angle(65)

car.Servo_init(42)
car.Servo_set_angle(0)
time.sleep(1)
```

Only the pan moves in this lesson, but the other outputs cannot float. `car.Motor_init()` plus `car.stop_motor()` brakes the motors — with the driver inputs floating, the right wheel can turn by itself. `car.Claw_init(11)` plus `car.Claw_set_angle(65)` parks the claw at its closed position so the pan's PWM cannot shake it. This setup is not the star of the lesson, but without it the car wanders on its own. `car.Servo_set_angle(0)` establishes a known scan start.

**(2) Sweep and return one degree at a time**

```python
while True:
    for angle in range(0, 181):        # 0 deg -> 180 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(180, -1, -1):   # 180 deg -> 0 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

`range(0, 181)` counts 0 to 180 (not including 181), writing each angle and waiting `STEP_MS` 15 ms in between. Commanding 180 directly makes the servo rush to the target and the loaded pan shakes; stepping is steady and easy to follow. A half-second pause at the end lets the bracket settle, then `range(180, -1, -1)` walks back with a -1 step. Change 181 to 91 to sweep only half the range.

#### **5.5 Experiment 2: Wi-Fi Connection and Remote Control**

![](media/intro_13.jpg)

The web page in Lesson 1 could only push text to the dot matrix; the page in this lesson really reaches out and moves hardware: three buttons on the phone turn the pan-tilt and one button measures distance, and the reading comes straight back to the page so you no longer have to watch the Shell. The car does not drive at all here — only the pan-tilt and the ultrasonic module obey the page.

##### **5.5.1 Expected Behavior:**

After power-on the Shell prints:

![](media/P_13.png)

With that address opened on the phone, the page appears:

| Action | Behavior |
| --- | --- |
| Tap **Left 180** | The pan-tilt swings left and the page angle becomes 180 |
| Tap **Center 90** | The pan-tilt returns to straight ahead (the start-up code sets `pan_angle = 90`, but the angle is applied on the first move) |
| Tap **Right 0** | The pan-tilt swings right |
| Tap **Measure distance** | The reading changes from `--` to the current distance (cm) |

![](media/A13.gif)

![](media/A13-1.jpg)

##### **5.5.2 Test Code:**

```python
import network
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from mini_tracked_tank_robot_web import WebServer

WIFI_SSID = 'your_wifi_ssid'
WIFI_PASS = 'your_wifi_password'

PAN_SERVO_PIN = 42
TRIG_PIN = 13
ECHO_PIN = 12

INDEX_HTML = """<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mini Tracked Tank Robot V4.0 - Network Test</title>
<style>
body{font-family:-apple-system,"Microsoft YaHei",sans-serif;text-align:center;
     background:#f2f3f5;margin:0;padding:16px}
.card{background:#fff;border-radius:14px;padding:16px;max-width:420px;margin:0 auto}
h2{margin:4px 0 16px;font-size:20px}
button{height:56px;font-size:17px;border:none;border-radius:12px;color:#fff;
       background:#3f51b5;margin:4px;width:30%}
.wide{width:100%;background:#009688;margin-top:16px}
p{font-size:17px;margin:12px 0}
b{color:#e53935;font-size:22px}
</style></head><body>
<div class="card">
<h2>Mini Tracked Tank Robot V4.0</h2>
<p>Pan-tilt angle: <b id="a">90</b> deg</p>
<button onclick="pan(180)">Left 180 deg</button>
<button onclick="pan(90)">Center 90 deg</button>
<button onclick="pan(0)">Right 0 deg</button>
<button class="wide" onclick="readD()">Measure distance</button>
<p>Distance ahead: <b id="d">--</b> cm</p>
</div>
<script>
function pan(v){
  fetch('/pan?angle='+v).then(r=>r.text()).then(t=>document.getElementById('a').innerText=t);
}
function readD(){
  document.getElementById('d').innerText='...';
  fetch('/distance').then(r=>r.text()).then(t=>document.getElementById('d').innerText=t);
}
</script>
</body></html>"""

car = MiniTrackedTankRobot()
car.Servo_init(PAN_SERVO_PIN)
car.Ultrasonic_init(TRIG_PIN, ECHO_PIN)

pan_angle = 90


def on_index(params):
    return INDEX_HTML


def on_pan(params):
    global pan_angle
    try:
        angle = int(params.get('angle', '90'))
    except ValueError:
        angle = 90
    if angle < 0:
        angle = 0
    if angle > 180:
        angle = 180
    pan_angle = angle
    car.Servo_set_angle(angle)
    return str(angle)


def on_distance(params):
    return str(car.Ultrasonic_distance())


# ==================== Connect to Wi-Fi ====================
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
print('Connecting to', WIFI_SSID)
wlan.connect(WIFI_SSID, WIFI_PASS)
while not wlan.isconnected():
    time.sleep(0.5)
    print('.', end='')
print()
print('WiFi connected')
print('Board IP: ' + wlan.ifconfig()[0])

server = WebServer(80)
server.route('/', on_index)
server.route('/pan', on_pan)
server.route('/distance', on_distance)

print('Web server started')

while True:
    server.handle()
    car.quiet_motor()          # Keep forcing the motors low while idle to cancel the crosstalk caused by servo movement
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **5.5.3 Flowchart:**

When a web request arrives, `server.handle()` looks up the matching callback by URL, runs it and then returns the result:

![](media/wifi_web_flow.png)

##### **5.5.4 Code Explanation:**

**(1) `/pan`: the address bar can break the servo**

```python
def on_pan(params):
    global pan_angle
    try:
        angle = int(params.get('angle', '90'))
    except ValueError:
        angle = 90
    if angle < 0:
        angle = 0
    if angle > 180:
        angle = 180
    pan_angle = angle
    car.Servo_set_angle(angle)
    return str(angle)
```

The `angle` parameter is parsed as an integer, falling back to 90 on `ValueError`, then clamped to 0-180 so the servo cannot hit its mechanical stop. The page buttons only send 180/90/0, but anyone can edit the URL, so clamping is not optional. The new angle is returned to the page for display and stored in `pan_angle`.

**(2) `/distance` returns one number**

```python
def on_distance(params):
    return str(car.Ultrasonic_distance())
```

One ultrasonic reading is returned as plain text; the page's `fetch` gets that text and writes it straight into the page with `innerText` — no number conversion or HTML wrapper needed.

**(3) Wi-Fi and routes, same as Lesson 1**

```python
# ==================== Connect to Wi-Fi ====================
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
print('Connecting to', WIFI_SSID)
wlan.connect(WIFI_SSID, WIFI_PASS)
while not wlan.isconnected():
    time.sleep(0.5)
    print('.', end='')
print()
print('WiFi connected')
print('Board IP: ' + wlan.ifconfig()[0])

server = WebServer(80)
server.route('/', on_index)
server.route('/pan', on_pan)
server.route('/distance', on_distance)
```

`STA_IF` client mode, `active(True)`, `connect()` with the credentials, and a dot-printing loop until connected; `ifconfig()[0]` is the phone's destination. Three `route()` calls bind the home page, pan and distance endpoints; `server.handle()` must run every iteration for the page to respond.

**(4) quiet_motor() cancels servo interference**

```python
while True:
    server.handle()
    car.quiet_motor()          # Keep forcing the motors low while idle to cancel the crosstalk caused by servo movement
```

This lesson never initializes the motors, yet the loop calls `car.quiet_motor()` every time — the current surge when the servo moves couples into the motor driver and makes the wheels twitch. Holding the motors quiet each iteration cancels that interference. Without it the symptom is 'the car drives itself even though no drive command was sent'.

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

(1) The servo does not move at all at power-on. First check whether the signal wire is on IO42 — `car.Servo_init(42)` only recognizes that pin, so a wrong pin or a missing connection means the servo never receives PWM and will not turn; if the Shell below Thonny also reports `OSError`, IO42 is most likely occupied by another program, so restart the board and try again.

(2) Running the code raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library was not saved to the board. Use Thonny's **Save to board** to put the library file into `lib/` and run it again.

(3) A Shell `NameError: name 'STEP_MS' isn't defined` means the line `STEP_MS = 15` was deleted or commented out; put it back and the servo moves again.

(4) The servo moves in jerks, or only sweeps half the range. Check whether `range(0, 181)` has been changed to 91 — that is the half-range version; change it back to 181 for a full 0° to 180°.

##### **5.8.2 Experiment: Wi-Fi Connection and Remote Control**

**If the Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Have the credentials been changed?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you run it, it will certainly not connect; change them to your own router's name and password.

(2) **Nothing at all in the Shell.** Press the RESET button on the board and try again; the previous program may be stuck.

![](media/RESET.png)

(3) **The Shell keeps printing dots and never gets an IP.** The Wi-Fi connection failed. The router must be **2.4 GHz**; the board does not support 5 GHz, and if you have no 2.4 GHz network, turn on your phone's hotspot (hotspots default to 2.4 GHz).

(4) **An IP appears but the page will not open.** The address needs `http://`, and the IP must be the one the Shell printed; the phone has to be on the same Wi-Fi, and the first three parts of both IPs must match.

(5) **Same subnet, still will not open.** Go into the router settings and turn off **AP isolation**; with it on, devices on the same Wi-Fi cannot reach each other.

(6) A Shell `ImportError: no module named 'mini_tracked_tank_robot_web'` means the WebServer library is not on the board. Use Thonny to save `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to `lib/` on the board and run again.

(7) The page opens but the buttons do nothing. Open the browser developer tools, look at Network and check the requests: if they stay pending the board's main loop is blocked by something else and `server.handle()` is not being called repeatedly, so look for a long delay or an endless loop in the main loop.

(8) A request returns 404 because the path registered with `server.route()` does not match the address used by `fetch` in the page — check the leading slash in particular: `/pan` and `/distance` must match character for character.

(9) The pan-tilt does not move or the distance stays 0. Check the pins first: `PAN_SERVO_PIN = 42`, ultrasonic `TRIG_PIN = 13` and `ECHO_PIN = 12`. With Trig and Echo swapped the reading stays 0 forever; if a pin is taken by another function you also get an `OSError`, so move to a free pin or stop the code that occupies it.
