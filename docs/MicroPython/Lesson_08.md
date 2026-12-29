### Lesson 8: The All-in-One Wi-Fi Car

#### **8.1 Introduction:**

![](media/lesson_intro_08.jpg)

What happens when every skill so far goes into one car? Manual driving, line-tracking, obstacle avoidance and follow-me — four modes, switchable from a single web page, with the matrix changing expressions and the pan-tilt and gripper adjustable on the fly. It is the longest program in the book and the most rewarding: getting four modes to coexist peacefully is the whole trick.

#### **8.2 Parts List:**

Components used in this lesson:

| ESP32-S3 development board ×1 | DRV8835 motor expansion board ×1 | Mini Tracked Tank Robot bottom assembly ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_03.png) | ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| Ultrasonic module ×1 | 8×16 LED dot matrix display ×1 | 9G servo (180°) ×1 |
| ![](../media/kit_05.png) | ![](../media/kit_06.png) | ![](../media/kit_13.png) |
| 5-channel I2C line-tracking sensor module ×1 | 2.4 GHz wireless router or phone hotspot ×1 | Large mechanical gripper (partially assembled) ×1 |
| ![](../media/kit_39.png) | ![](media/wifi.png) | ![](../media/kit_08.png) |

**⚠️Everything was installed in Chapter 2. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **8.3 Experiment: Wi-Fi Multi-Function Car**

The code of the previous seven lessons is combined into one program here: manual remote control, line-tracking, obstacle avoidance and following, with the four modes switched from a single web page, the dot matrix changing expression along with them, and the pan-tilt and gripper adjustable at any time. The longest program in the book — the hard part is getting the four modes to coexist.

##### **8.3.1 Expected Behavior:**

The Shell prints:

![](media/P_15.png)

The phone page has four mode buttons along the top and the arrow, pan and gripper buttons below.

| Mode | dot matrix | Behavior |
| --- | --- | --- |
| Manual | Smiley | Drive with the arrows, stops 1.5 s after release |
| Line tracking | Screen off | Follows the line by itself, modes can still be switched from the page |
| Avoidance | Exclamation mark | Stops at an obstacle, looks left and right, then goes around |
| Following | Heart | Follows your hand at 30 to 50 cm |

All four modes can be switched at any time, and the car stops briefly at the moment of switching (`car.stop_motor()` inside `set_mode()`), recenters the pan-tilt and then enters the new mode.

![](media/08.gif)

**Screenshot of the web page:**

![](media/A15-1.jpg)

##### **8.3.2 Test Code:**

```python
import network
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from mini_tracked_tank_robot_web import WebServer

WIFI_SSID = 'your_wifi_ssid'
WIFI_PASS = 'your_wifi_password'

# ==================== Parameters ====================
MANUAL_TIMEOUT = 1500      # Manual mode command timeout (ms)
SERVO_STEP = 15            # Pan-tilt step angle per press
CLAW_OPEN = 125
CLAW_CLOSE = 65

BASE_SPEED = 115           # Line tracking straight speed
SPIN_SPEED = 125           # Outer wheel speed for sharp turns
INNER_SPEED = 95           # Inner wheel reverse speed for sharp turns

SAFE_DISTANCE = 30         # Following: advance at 30-50 cm
CLOSE_FOLLOW = 10          # Following: back off below 10 cm
MAX_DISTANCE = 50
CLOSE_AVOID = 15           # Avoidance: anything closer than 15 cm is an obstacle

# Avoidance state machine, so a delay does not stall the web page
AV_GO, AV_LEFT, AV_RIGHT, AV_TURN, AV_TURNING = 0, 1, 2, 3, 4

INDEX_HTML = """<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Mini Tracked Tank Robot V4.0 - Wi-Fi Multi-Function Car</title>
<style>
body{font-family:-apple-system,"Microsoft YaHei",sans-serif;text-align:center;
     background:#f2f3f5;margin:0;padding:16px}
.card{background:#fff;border-radius:14px;padding:16px;max-width:440px;margin:0 auto}
h2{margin:4px 0 10px;font-size:20px}
.dist{font-size:16px;color:#666;margin:0 0 14px}
.dist b{color:#e53935;font-size:20px}
button{font-size:22px;border:none;border-radius:14px;color:#fff;
       user-select:none;-webkit-tap-highlight-color:transparent;touch-action:none}
.modes{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;margin-bottom:14px}
.modes button{height:46px;font-size:16px;background:#3f51b5}
.on{background:#e53935 !important}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.grid button{height:66px;font-size:20px}
.f{background:#4caf50}.b{background:#f44336}.l{background:#ff9800}
.r{background:#2196f3}.s{background:#607d8b}
.p{background:#9c27b0}.c{background:#009688}
p.tip{font-size:14px;color:#999;margin:14px 0 0}
</style></head><body>
<div class="card">
<h2>Current mode: <span id="m">Manual control</span></h2>
<p class="dist">Distance ahead: <b id="d">--</b> cm</p>
<div class="modes">
<button id="b-manual" class="on" onclick="mode('manual')">Manual control</button>
<button id="b-line" onclick="mode('line')">Line tracking</button>
<button id="b-avoid" onclick="mode('avoid')">Ultrasonic avoidance</button>
<button id="b-follow" onclick="mode('follow')">Ultrasonic following</button>
</div>
<div class="grid">
<button class="p" onclick="go('servo_plus')">Pan-tilt &lt;</button>
<button class="f" onpointerdown="go('forward')" onpointerup="go('stop')" onpointercancel="go('stop')"
        onpointerleave="go('stop')">↑</button>
<button class="p" onclick="go('servo_minus')">Pan-tilt &gt;</button>
<button class="l" onpointerdown="go('left')" onpointerup="go('stop')" onpointercancel="go('stop')"
        onpointerleave="go('stop')">←</button>
<button class="s" onclick="go('stop')">■</button>
<button class="r" onpointerdown="go('right')" onpointerup="go('stop')" onpointercancel="go('stop')"
        onpointerleave="go('stop')">→</button>
<button class="c" onclick="go('claw_close')">Claw close</button>
<button class="b" onpointerdown="go('backward')" onpointerup="go('stop')" onpointercancel="go('stop')"
        onpointerleave="go('stop')">↓</button>
<button class="c" onclick="go('claw_open')">Claw open</button>
</div>
</div>

<script>
var names={manual:'Manual control',line:'Line tracking',avoid:'Ultrasonic avoidance',follow:'Ultrasonic following'};
function mode(m){
  document.getElementById('m').innerText=names[m];
  for(var k in names){
    document.getElementById('b-'+k).className=(k===m)?'on':'';
  }
  fetch('/cmd?mode='+m).catch(function(){});
}
function go(cmd){ fetch('/cmd?move='+cmd).catch(function(){}); }
setInterval(function(){
  fetch('/distance').then(function(r){return r.text();})
    .then(function(t){document.getElementById('d').innerText=t;})
    .catch(function(){});
},1000);
</script>
</body></html>"""

# ==================== Glyphs ====================
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])
alert = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5F,
    0x5F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
])
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])

# ==================== Initialisation ====================
car = MiniTrackedTankRobot()
car.Motor_init()
car.Ultrasonic_init(13, 12)
car.Servo_init(42)
car.Claw_init(11)
car.Claw_set_angle(CLAW_CLOSE)     # Same as the Arduino version: clamp to 65 deg at power-on
car.Matrix_init(9, 8)
car.Matrix_display(smile)
car.stop_motor()

mode = 'manual'
last_cmd = time.ticks_ms()
pan_angle = 90
left_distance = 0
right_distance = 0
av_step = AV_GO
av_time = 0
last_dir = 0
lost_start = 0
last_line_read = 0
last_follow_check = 0


def show_mode_icon():
    # The matrix and line sensors share io8/io9: in line-tracking mode turn the display off and hand the bus to I2C
    if mode == 'line':
        car.Matrix_init(9, 8)
        car.Matrix_off()
        car.Line_init(9, 8)
        return

    car.Matrix_init(9, 8)          # This also releases the I2C bus
    if mode == 'manual':
        car.Matrix_display(smile)
    elif mode == 'avoid':
        car.Matrix_display(alert)
    else:
        car.Matrix_display(heart)


def set_mode(m):
    global mode, av_step, lost_start, pan_angle, last_cmd
    if m not in ('manual', 'line', 'avoid', 'follow'):
        return

    changed = (mode != m)
    mode = m
    car.stop_motor()
    av_step = AV_GO
    lost_start = 0
    pan_angle = 90
    car.Servo_set_angle(90)
    last_cmd = time.ticks_ms()

    if changed:
        show_mode_icon()


# ==================== 1. Line tracking ====================
def run_line():
    global last_dir, lost_start, last_line_read

    if time.ticks_diff(time.ticks_ms(), last_line_read) < 5:
        return
    last_line_read = time.ticks_ms()

    A, B, C, D, E = car.Line_get()
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    if state != 0:
        lost_start = 0

    if state in (0b00100, 0b01110, 0b11111):
        car.drive(BASE_SPEED, BASE_SPEED)
        last_dir = 0
    elif state == 0b01100:
        car.drive(85, BASE_SPEED)
        last_dir = 1
    elif state in (0b01000, 0b11100):
        car.drive(45, SPIN_SPEED)
        last_dir = 1
    elif state in (0b11000, 0b10000):
        car.drive(-INNER_SPEED, SPIN_SPEED)
        last_dir = 1
    elif state == 0b00110:
        car.drive(BASE_SPEED, 85)
        last_dir = 2
    elif state in (0b00010, 0b00111):
        car.drive(SPIN_SPEED, 45)
        last_dir = 2
    elif state in (0b00011, 0b00001):
        car.drive(SPIN_SPEED, -INNER_SPEED)
        last_dir = 2
    elif state == 0b00000:
        # All five sensors off the line: search in the last known direction
        if lost_start == 0:
            lost_start = time.ticks_ms()
        if time.ticks_diff(time.ticks_ms(), lost_start) < 1500:
            if last_dir == 1:
                car.drive(-INNER_SPEED, SPIN_SPEED)
            elif last_dir == 2:
                car.drive(SPIN_SPEED, -INNER_SPEED)
            else:
                car.stop_motor()
        else:
            car.stop_motor()

    # Other combinations are sensor transitions: keep the last motor command


# ==================== 2. Following ====================
def run_follow():
    global last_follow_check

    if time.ticks_diff(time.ticks_ms(), last_follow_check) < 100:
        return
    last_follow_check = time.ticks_ms()

    d = car.Ultrasonic_distance()
    if SAFE_DISTANCE < d <= MAX_DISTANCE:
        car.forward(150, 150)
    elif 0 < d < CLOSE_FOLLOW:
        car.back(105, 150)
    else:
        car.stop_motor()


# ==================== 3. Avoidance ====================
def run_avoidance():
    global av_step, av_time, pan_angle, left_distance, right_distance

    now = time.ticks_ms()

    if av_step == AV_GO:
        d = car.Ultrasonic_distance()
        if 0 < d <= CLOSE_AVOID:
            car.stop_motor()
            pan_angle = 180
            car.Servo_set_angle(180)
            av_time = now
            av_step = AV_LEFT
        else:
            car.forward(150, 150)

    elif av_step == AV_LEFT:
        if time.ticks_diff(now, av_time) >= 300:
            left_distance = car.Ultrasonic_distance()
            pan_angle = 0
            car.Servo_set_angle(0)
            av_time = now
            av_step = AV_RIGHT

    elif av_step == AV_RIGHT:
        if time.ticks_diff(now, av_time) >= 300:
            right_distance = car.Ultrasonic_distance()
            pan_angle = 90
            car.Servo_set_angle(90)
            av_time = now
            av_step = AV_TURN

    elif av_step == AV_TURN:
        if time.ticks_diff(now, av_time) >= 100:
            if left_distance > right_distance:
                car.left(255, 255)
            else:
                car.right(255, 255)
            av_time = now
            av_step = AV_TURNING

    elif av_step == AV_TURNING:
        if time.ticks_diff(now, av_time) >= 500:
            car.stop_motor()
            av_step = AV_GO


# ==================== Web requests ====================
def on_index(params):
    return INDEX_HTML


def on_cmd(params):
    global last_cmd, pan_angle

    if 'mode' in params:
        set_mode(params['mode'])
        return 'OK'

    move = params.get('move', '')

    # Pan-tilt and gripper: available in every mode
    if move == 'servo_plus':
        pan_angle = min(180, pan_angle + SERVO_STEP)
        car.Servo_set_angle(pan_angle)
    elif move == 'servo_minus':
        pan_angle = max(0, pan_angle - SERVO_STEP)
        car.Servo_set_angle(pan_angle)
    elif move == 'claw_open':
        car.Claw_set_angle(CLAW_OPEN)
    elif move == 'claw_close':
        car.Claw_set_angle(CLAW_CLOSE)
    else:
        # Driving command: switch back to manual mode first, then execute
        if mode != 'manual':
            set_mode('manual')
        last_cmd = time.ticks_ms()
        if move == 'forward':
            car.forward(180, 180)
        elif move == 'backward':
            car.back(180, 180)
        elif move == 'left':
            car.left(180, 180)
        elif move == 'right':
            car.right(180, 180)
        else:
            car.stop_motor()

    return 'OK'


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
print('Board IP: ' + wlan.ifconfig()[0])

server = WebServer(80)
server.route('/', on_index)
server.route('/cmd', on_cmd)
server.route('/distance', on_distance)

print('Web server started, manual mode by default')

while True:
    server.handle()

    if mode == 'line':
        run_line()
    elif mode == 'avoid':
        run_avoidance()
    elif mode == 'follow':
        run_follow()
    elif time.ticks_diff(time.ticks_ms(), last_cmd) > MANUAL_TIMEOUT:
        car.stop_motor()
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **8.3.3 Flowchart:**

The main loop dispatches by mode, and `mode` decides which of the four is running:

![](media/multi_mode_flow.png)

##### **8.3.4 Code Explanation:**

**(1) IO8/IO9 are shared — hand the bus back**

```python
def show_mode_icon():
    # The matrix and line sensors share io8/io9: in line-tracking mode turn the display off and hand the bus to I2C
    if mode == 'line':
        car.Matrix_init(9, 8)
        car.Matrix_off()
        car.Line_init(9, 8)
        return

    car.Matrix_init(9, 8)          # This also releases the I2C bus
    if mode == 'manual':
        car.Matrix_display(smile)
    elif mode == 'avoid':
        car.Matrix_display(alert)
    else:
        car.Matrix_display(heart)
```

The matrix uses software timing on IO8/IO9 and the line sensor uses hardware I2C on the same pins. In line mode `Matrix_off()` blanks the display and `Line_init()` gives the pins to I2C, so no icon is shown. In other modes `Matrix_init()` releases I2C, takes the pins back and draws the appropriate face. The order cannot be reversed, or the display garbles or the sensor reads nothing.

**(2) Reset on a mode change; ignore repeated clicks**

```python
def set_mode(m):
    global mode, av_step, lost_start, pan_angle, last_cmd
    if m not in ('manual', 'line', 'avoid', 'follow'):
        return

    changed = (mode != m)
    mode = m
    car.stop_motor()
    av_step = AV_GO
    lost_start = 0
    pan_angle = 90
    car.Servo_set_angle(90)
    last_cmd = time.ticks_ms()

    if changed:
        show_mode_icon()
```

The mode name is validated against a tuple. Switching resets four things together — stop the motors, reset the avoidance state machine, clear the line-loss timer and center the pan — so leftovers from the old mode cannot leak in. Refreshing `last_cmd` is part of it: without it a fresh switch is immediately considered timed out and manual mode stops, looking like 'the button did nothing'. `changed` avoids repeatedly re-initializing I2C for clicks on the current mode.

**(3) Each mode keeps its own clock; no sleep()**

```python
def run_line():
    global last_dir, lost_start, last_line_read

    if time.ticks_diff(time.ticks_ms(), last_line_read) < 5:
        return
    last_line_read = time.ticks_ms()
```

The first two lines use `ticks_diff()` as a non-blocking throttle: if too little time has passed, return without reading. You cannot replace it with `sleep()` because all modes and the web handler share one loop — any sleep stalls them all. Line tracking runs every 5 ms, following every 100 ms, and avoidance uses `av_time` steps of 300/100/500 ms; the three rhythms coexist because each function checks its own timestamp.

**(4) Avoidance is a five-step state machine**

```python
def run_avoidance():
    global av_step, av_time, pan_angle, left_distance, right_distance

    now = time.ticks_ms()

    if av_step == AV_GO:
        d = car.Ultrasonic_distance()
        if 0 < d <= CLOSE_AVOID:
            car.stop_motor()
            pan_angle = 180
            car.Servo_set_angle(180)
            av_time = now
            av_step = AV_LEFT
        else:
            car.forward(150, 150)

    elif av_step == AV_LEFT:
        if time.ticks_diff(now, av_time) >= 300:
            left_distance = car.Ultrasonic_distance()
            pan_angle = 0
            car.Servo_set_angle(0)
            av_time = now
            av_step = AV_RIGHT
```

`AV_GO` drives and measures the front; inside `CLOSE_AVOID` it stops and turns the pan left, entering `AV_LEFT`. After 300 ms it reads the left distance, `AV_RIGHT` reads the right, `AV_TURN` compares them and turns toward the clearer side, and `AV_TURNING` runs 500 ms before returning to `AV_GO`. Each step does one thing and returns; `ticks_diff()` decides when to advance, so the web page stays responsive throughout.

**(5) Drive commands switch back to manual first**

```python
    move = params.get('move', '')

    # Pan-tilt and gripper: available in every mode
    if move == 'servo_plus':
        pan_angle = min(180, pan_angle + SERVO_STEP)
        car.Servo_set_angle(pan_angle)
    elif move == 'servo_minus':
        pan_angle = max(0, pan_angle - SERVO_STEP)
        car.Servo_set_angle(pan_angle)
    elif move == 'claw_open':
        car.Claw_set_angle(CLAW_OPEN)
    elif move == 'claw_close':
        car.Claw_set_angle(CLAW_CLOSE)
    else:
        # Driving command: switch back to manual mode first, then execute
        if mode != 'manual':
            set_mode('manual')
        last_cmd = time.ticks_ms()
        if move == 'forward':
```

A URL with `mode` switches mode and returns; `move` selects an action. Servo and claw commands come first and work in any mode, with `min`/`max` limiting the angle and `SERVO_STEP` moving 15 degrees per tap. Drive commands go through `else` and **call `set_mode('manual')` before issuing the action** — line or avoidance logic would otherwise override the next iteration. This lesson has the right order: set_mode first, then drive. Reversing it would make the car twitch once and stop because `set_mode()` contains a stop.

**(6) Web first, four mutually exclusive branches**

```python
while True:
    server.handle()

    if mode == 'line':
        run_line()
    elif mode == 'avoid':
        run_avoidance()
    elif mode == 'follow':
        run_follow()
    elif time.ticks_diff(time.ticks_ms(), last_cmd) > MANUAL_TIMEOUT:
        car.stop_motor()
```

Every loop starts with `server.handle()` and then runs exactly one of line, avoidance and follow according to `mode`. Manual mode has no function: the final timeout branch stops the car after `MANUAL_TIMEOUT` without a command, as in Lesson 2. When a callback changes `mode`, the next iteration naturally runs the new logic.

#### **8.4 Parameters:**

| Item | Parameter |
| --- | --- |
| Modes | manual / line / avoid / follow |
| Gripper angles | open 125°, closed 65° |
| Matrix and tracking | share IO8 / IO9, used one at a time by mode |

#### **8.5 Wiring:**

| Module | Pin | Development board GPIO |
| --- | --- | :---: |
| Left wheel motor | AIN / AEN | IO38 / IO21 |
| Right wheel motor | BIN / BEN | IO40 / IO41 |
| Ultrasonic | Trig / Echo | IO13 / IO12 |
| dot matrix | CLK / DIN | IO9 / IO8 |
| Line-tracking I2C | SCL / SDA | IO9 / IO8 |
| Pan-tilt servo | Signal | IO42 |
| Gripper servo | Signal | IO11 |

- ⚠️**Note**: the components in the wiring diagram only illustrate the connections; there is no need to take the ultrasonic module's housing apart for the actual wiring.

Note that **IO8 / IO9 appear twice**, and this is not a typo: the dot matrix is a **fake I2C** with bit-banged timing while the line sensor is real hardware I2C, and the two compete for the same pair of pins, so the code switches between them by time slot.

![](media/PRO15.png)

#### **8.6 Troubleshooting:**

##### **8.6.1 Experiment: Wi-Fi Multi-Function Car**

**If the Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Have the credentials been changed?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you run it, it will certainly not connect; change them to your own router's name and password.

(2) **Nothing at all in the Shell.** Press the RESET button on the board and try again; the previous program may be stuck.

![](media/RESET.png)

(3) **The Shell keeps printing dots and never gets an IP.** The Wi-Fi connection failed. The router must be **2.4 GHz**; the board does not support 5 GHz, and if you have no 2.4 GHz network, turn on your phone's hotspot (hotspots default to 2.4 GHz).

(4) **An IP appears but the page will not open.** The address needs `http://`, and the IP must be the one the Shell printed; the phone has to be on the same Wi-Fi, and the first three parts of both IPs must match.

(5) **Same subnet, still will not open.** Go into the router settings and turn off **AP isolation**; with it on, devices on the same Wi-Fi cannot reach each other.

(6) A Shell `ImportError: no module named 'mini_tracked_tank_robot_web'` means the WebServer library is not on the board. Use Thonny to save `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to `lib/` on the board and run again.

(7) The matrix going dark after switching to line mode is normal, not a fault: the matrix and the line sensor share IO8 and IO9, and `show_mode_icon()` calls `car.Matrix_off()` first and then hands the bus to `car.Line_init(9, 8)`. It lights back up with the smiley when you switch back to manual, so do not change pins for the sake of the matrix — an I2C conflict raises `OSError` immediately.

(8) If the car does not move in line mode and the Shell shows no error, first check that the line sensor's 4-pin connector is firmly seated, then whether the car is off the line — when all five readings are 0 (`state == 0b00000`) and there is no remembered direction, the code stops the car. Put the car back on the line and push the connector fully home.
