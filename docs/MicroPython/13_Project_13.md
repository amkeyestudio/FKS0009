### Project 13: Wi-Fi Connection and Remote Control

#### **1. Introduction:**

![](media/intro_13.jpg)

The web page in Lesson 12 could only push text to the dot matrix; the page in this lesson really reaches out and moves hardware: three buttons on the phone turn the pan-tilt and one button measures distance, and the reading comes straight back to the page so you no longer have to watch the Shell. The car does not drive at all here — only the pan-tilt and the ultrasonic module obey the page.


#### **2. Parts List:**
Components used in this lesson:

| 9G servo (180°, with cross arm) ×1 | Ultrasonic module ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_05.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 2.4 GHz wireless router or phone hotspot ×1 |  |
| ![](../media/kit_03.png) | ![](media/wifi.png) |  |

**⚠️The pan-tilt and the ultrasonic sensor were installed back in Chapter 2. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Wi-Fi mode | STA, 2.4 GHz only |
| Web port | 80 |
| Pan servo signal pin | IO42 |
| Pan range | 0° to 180° (0° points right, 180° points left) |
| Ultrasonic Trig / Echo | IO13 / IO12 |
| Ranging timeout | 25 ms |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| Pan servo signal | IO42 |
| Ultrasonic Trig | IO13 |
| Ultrasonic Echo | IO12 |

> **Note**: the components in the wiring diagram only illustrate the connections; there is no need to take the ultrasonic module's housing apart for the actual wiring.

![](media/PRO13.png)

#### **5. Flowchart:**

When a web request arrives, `server.handle()` looks up the matching callback by URL, runs it and then returns the result:

![](media/wifi_web_flow.png)

#### **6. Test Code:**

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
#### **7. Expected Behavior:**
After power-on the Shell prints:

![](media/P_13.png)

With that address opened on the phone, the page appears:

| Action | Behavior |
| --- | --- |
| Tap **Left 180** | The pan-tilt swings left and the page angle becomes 180 |
| Tap **Center 90** | The pan-tilt returns to straight ahead |
| Tap **Right 0** | The pan-tilt swings right |
| Tap **Measure distance** | The reading changes from `--` to the current distance (cm) |

![](media/A13.gif)

![](media/A13-1.jpg)

#### **8. Code Explanation:**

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

One ultrasonic reading is converted with `str()` and returned as plain text; the page's `fetch` gets that text and `parseInt` turns it into a number — no HTML wrapper needed.

**(3) Wi-Fi and routes, same as lesson 12**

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

#### **9. Troubleshooting:**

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
