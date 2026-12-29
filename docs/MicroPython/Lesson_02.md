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

In the previous lesson the car was only a glowing ornament; in this lesson it moves on its own for the first time. The board-level library wraps direction and speed control into a few actions — forward, backward, turn left, turn right, stop — and you only give an integer speed; the last stretch ramps the duty cycle up and down so the car builds speed and eases to a stop.

##### **2.3.1 Expected Behavior:**

After power-on the smiley is displayed and the car stays stopped; one second later the loop starts and executes in order:

1. Forward for 2 seconds (heart on the dot matrix);
2. Stop for 0.5 seconds (the dot matrix still shows the heart);
3. Backward for 2 seconds (down arrow on the dot matrix);
4. Stop for 0.5 seconds;
5. Turn right in place for 1.5 seconds (right arrow displayed);
6. Stop for 0.5 seconds;
7. Turn left in place for 1.5 seconds (left arrow displayed);
8. Stop for 1 second;
9. Speed control: duty cycle 0→255→0, the car speed changes smoothly with the duty cycle and the heart scrolls in sync;
10. Stop for 2 seconds and return to step 1.

The Shell prints the current action at the same time (115200). If the car runs one round of **forward — backward — right turn — left turn — speed control** and the dot matrix icon follows each action, it is working correctly. If a turn goes the opposite way from what you expect, do not rush to change the program: first check channels A/B and the left/right wheels against the wiring table in 2.6.

![](media/A2.gif)

![](media/P_02.png)

##### **2.3.2 Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Matrix_init(9, 8)

SPEED_RUN = 150
SPEED_TURN = 150

heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
arrow_down = bytes([
    0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7E, 0xFE,
    0xFE, 0x7E, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
])
# Arrow glyph shown on the dot matrix when turning left
arrow_left = bytes([
    0x00, 0x00, 0x00, 0x18, 0x18, 0x18, 0x18, 0x18,
    0x18, 0xFF, 0x7E, 0x3C, 0x18, 0x00, 0x00, 0x00
])
arrow_right = bytes([
    0x00, 0x00, 0x00, 0x18, 0x3C, 0x7E, 0xFF, 0x18,
    0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

car.stop_motor()
car.Matrix_display(smile)
print('Motor driving experiment started')
time.sleep(1)

while True:
    print('Forward (heart icon)')
    car.Matrix_display(heart)
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)

    print('Backward (down arrow)')
    car.Matrix_display(arrow_down)
    car.back(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)

    print('Turn right in place')
    car.Matrix_display(arrow_right)
    car.right(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(1500)
    car.stop_motor()
    time.sleep_ms(500)

    print('Turn left in place')
    car.Matrix_display(arrow_left)
    car.left(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(1500)
    car.stop_motor()
    time.sleep_ms(1000)

    # Speed sweep: duty 0 -> 255 -> 0 with the matrix scrolling in sync
    print('Accelerating: 0 -> 255')
    for duty in range(0, 256, 5):
        car.forward(duty, duty)          # Only forward() sets the direction together with the duty
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)

    print('Decelerating: 255 -> 0')
    for duty in range(255, -1, -5):
        car.forward(duty, duty)
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)

    car.stop_motor()
    print('Stopped, next round in 2 seconds')
    time.sleep(2)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **2.3.3 Flowchart:**

The speed is signed; a single branch decides both the direction pin and the duty cycle:

![](media/motor_flow.png)

##### **2.3.4 Code Explanation:**

**(1) Every action needs its own stop**

```python
while True:
    print('Forward (heart icon)')
    car.Matrix_display(heart)
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)
```

`car.forward(left, right)` takes two duty cycles; both positive drives forward, and equal values go straight. You must call `car.stop_motor()` afterwards or the car keeps going — `time.sleep()` only decides how long this iteration waits. Backward uses `car.back()`, which reverses the direction pins inside the library; `car.right()` and `car.left()` reverse the two wheels to pivot rather than turn in a wide arc. Speed 150 is the measured value that overcomes the startup dead zone; values in the tens make the wheels hum without moving.

**(2) Speed ramp and frame changes**

```python
    # Speed sweep: duty 0 -> 255 -> 0 with the matrix scrolling in sync
    print('Accelerating: 0 -> 255')
    for duty in range(0, 256, 5):
        car.forward(duty, duty)          # Only forward() sets the direction together with the duty
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)
```

`range(0, 256, 5)` raises the duty cycle by 5 to 255, so speed climbs smoothly; `car.forward()` is used because it also sets the direction to forward. The loop runs every 20 ms and raises the duty by 5 each time, while `step` cycles 0-15 to slice the heart bitmap for the scrolling display. `duty % 20 == 0` is true once every 4 loop iterations (about 80 ms), so the frame changes every 80 ms — changing it every iteration would roll all 16 frames several times and look like flicker. Deceleration uses `range(255, -1, -5)`.

#### **2.4 Experiment 2: Wi-Fi Car Control**

![](media/intro_14.jpg)

Your phone becomes the remote, and this time it is driving the car. A set of direction buttons on the page: hold one and the car moves, let go and it stops. Wi-Fi has no directionality, so it works through a wall or with your back to the car; the price is variable latency, so the same 1.5 s stop-if-silent rule applies.

##### **2.4.1 Expected Behavior:**

The Shell prints:

![](media/P_14.png)

The phone page shows a set of direction buttons; hold one down and the car keeps moving, let go and it stops at once (the command callback does not print to the Shell, so just watch the car):

| Action | Car |
| --- | --- |
| Press ↑ | Both wheels forward |
| Press ↓ | Both wheels reverse |
| Press ← | Pivots left |
| Press → | Pivots right |
| Release / press stop | Stops immediately |
| Turn the phone's Wi-Fi off | Stops itself after 1.5 s |

![](media/A14.gif)

![](media/A14-1.jpg)

##### **2.4.2 Test Code:**

```python
import network
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from mini_tracked_tank_robot_web import WebServer

WIFI_SSID = 'your_wifi_ssid'
WIFI_PASS = 'your_wifi_password'

SPEED_RUN = 180
SPEED_TURN = 180
STOP_AFTER = 1500          # Auto stop when a command times out (ms)

INDEX_HTML = """<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Mini Tracked Tank Robot V4.0 - Remote Car</title>
<style>
body{font-family:-apple-system,"Microsoft YaHei",sans-serif;text-align:center;
     background:#f2f3f5;margin:0;padding:16px}
.card{background:#fff;border-radius:14px;padding:16px;max-width:420px;margin:0 auto}
h2{margin:4px 0 16px;font-size:20px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
button{height:72px;font-size:24px;border:none;border-radius:14px;color:#fff;
       user-select:none;-webkit-tap-highlight-color:transparent;touch-action:none}
.f{background:#4caf50}.b{background:#f44336}.l{background:#ff9800}
.r{background:#2196f3}.s{background:#607d8b}
.blank{background:transparent}
p{font-size:15px;color:#888;margin-top:14px}
</style></head><body>
<div class="card">
<h2>Hold a direction button to drive</h2>
<div class="grid">
<div class="blank"></div>
<button class="f" onpointerdown="go('f')" onpointerup="go('s')" onpointercancel="go('s')" onpointerleave="go('s')">↑</button>
<div class="blank"></div>
<button class="l" onpointerdown="go('l')" onpointerup="go('s')" onpointercancel="go('s')" onpointerleave="go('s')">←</button>
<button class="s" onclick="go('s')">■</button>
<button class="r" onpointerdown="go('r')" onpointerup="go('s')" onpointercancel="go('s')" onpointerleave="go('s')">→</button>
<div class="blank"></div>
<button class="b" onpointerdown="go('b')" onpointerup="go('s')" onpointercancel="go('s')" onpointerleave="go('s')">↓</button>
<div class="blank"></div>
</div>
<p>Release to stop automatically, it also stops after 1.5 s without commands</p>
</div>
<script>
function go(d){ fetch('/cmd?d='+d).catch(function(){}); }
</script>
</body></html>"""

car = MiniTrackedTankRobot()
car.Motor_init()
car.stop_motor()

last_cmd = time.ticks_ms()


def on_index(params):
    return INDEX_HTML


def on_cmd(params):
    global last_cmd
    last_cmd = time.ticks_ms()
    cmd = params.get('d', 's')

    if cmd == 'f':
        car.forward(SPEED_RUN, SPEED_RUN)
    elif cmd == 'b':
        car.back(SPEED_RUN, SPEED_RUN)
    elif cmd == 'l':
        car.left(SPEED_TURN, SPEED_TURN)
    elif cmd == 'r':
        car.right(SPEED_TURN, SPEED_TURN)
    else:
        car.stop_motor()
    return 'OK'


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

print('Remote car ready')

while True:
    server.handle()

    # Stop when no command arrives in time
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **2.4.3 Flowchart:**

From your finger going down to the wheels turning, the signal passes through three layers: the browser, the router and the board:

![](media/wifi_car_flow.png)

##### **2.4.4 Code Explanation:**

**(1) Refresh the timer first; unknown values stop**

```python
def on_cmd(params):
    global last_cmd
    last_cmd = time.ticks_ms()
    cmd = params.get('d', 's')

    if cmd == 'f':
        car.forward(SPEED_RUN, SPEED_RUN)
    elif cmd == 'b':
        car.back(SPEED_RUN, SPEED_RUN)
    elif cmd == 'l':
        car.left(SPEED_TURN, SPEED_TURN)
    elif cmd == 'r':
        car.right(SPEED_TURN, SPEED_TURN)
    else:
        car.stop_motor()
    return 'OK'
```

`last_cmd` is set to the current time on every request before the command is dispatched, so any request counts as 'the phone is still here'. `f/b/l/r` call the four board methods; everything else, including the `s` sent on release, calls `stop_motor()`. The default `'s'` means a missing parameter leaves the car stopped.

**(2) Web: press to drive, release to stop**

```javascript
<script>
function go(d){ fetch('/cmd?d='+d).catch(function(){}); }
</script>
```

Each direction button binds `onpointerdown` and `onpointerup`: press sends `go('f')` to drive, release, cancel, or leaving the button sends `go('s')` to stop. `go()` builds a GET request like `/cmd?d=f`; `.catch()` swallows network errors so a lost release packet does not break the page. The `touch-action:none` style disables long-press selection and scroll gestures so the button stays held — closer to a real remote than click-to-step.

**(3) Timeout: at most 1.5 seconds of runaway**

```python
while True:
    server.handle()

    # Stop when no command arrives in time
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()
```

The loop calls `server.handle()` and then checks elapsed time with `ticks_diff()`. Wi-Fi drops packets, phones lock, and people walk out of range — in those cases the release command may never reach the board. The timeout stops the car within 1.5 s instead of letting it run away; change `STOP_AFTER` to tune the protection.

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

(1) The Shell below Thonny reports `ImportError` and neither the dot matrix nor the motors respond. The board-level library was not saved to the `lib/` directory on the board. Save `mini_tracked_tank_robot.py` there and run the code again.

(2) The Shell is clean but the wheels only buzz without turning; in most cases the speed is too low and does not overcome the starting dead zone. `SPEED_RUN = 150` and `SPEED_TURN = 150` in the code are measured values that can actually drive the car; set the speed to that order of magnitude and try again, not something like ten or twenty.

(3) The car moves backward when it should move forward, or turns the wrong way. First check whether the two speed parameters are swapped in the `car.forward()`, `car.back()`, `car.right()`, and `car.left()` calls, then check channels A and B and the left/right wheels against the wiring table. Once you confirm channel A drives the left wheel, the actions become correct.

(4) The Shell reports `NameError: name 'SPEED_RUN' isn't defined`, which usually means the constant was renamed while editing the code but the old name is still used below. Make `SPEED_RUN` and `SPEED_TURN` above the loop and the call sites use the same names.

##### **2.7.2 Experiment: Wi-Fi Car Control**

**If the Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Have the credentials been changed?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you run it, it will certainly not connect; change them to your own router's name and password.

(2) **Nothing at all in the Shell.** Press the RESET button on the board and try again; the previous program may be stuck.

![](media/RESET.png)

(3) **The Shell keeps printing dots and never gets an IP.** The Wi-Fi connection failed. The router must be **2.4 GHz**; the board does not support 5 GHz, and if you have no 2.4 GHz network, turn on your phone's hotspot (hotspots default to 2.4 GHz).

(4) **An IP appears but the page will not open.** The address needs `http://`, and the IP must be the one the Shell printed; the phone has to be on the same Wi-Fi, and the first three parts of both IPs must match.

(5) **Same subnet, still will not open.** Go into the router settings and turn off **AP isolation**; with it on, devices on the same Wi-Fi cannot reach each other.

(6) A Shell `ImportError: no module named 'mini_tracked_tank_robot_web'` means the WebServer library is not on the board. Use Thonny to save `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to `lib/` on the board and run again.

(7) If the car moves in a stuttering way, the router signal is probably weak or the 2.4 GHz band too crowded. Move the phone and the car closer together, or go into the router settings and change channel (1, 6 and 11 do not overlap).

(8) If one wheel is clearly slower while turning, check the battery first — the current can peak at 300 mA the instant Wi-Fi transmits, and with a low battery the voltage sags, the PWM output collapses and one side stops turning. Charge the battery or try a fresh one.
