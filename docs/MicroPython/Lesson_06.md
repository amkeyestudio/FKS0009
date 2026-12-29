### Lesson 6: Gripper & Soccer Competition Car

#### **6.1 Introduction:**

![](media/intro_09.jpg)

Driving around is only half the fun — the car should be able to grab things. The 3D-printed gripper at the front opens to 125° and closes to 65°. Experiment 1 works the jaws open and shut to get a feel for them; Experiment 2 plays a real match: drive from a web page, keep score on screen, and the dot matrix grins when you score.

#### **6.2 Parts List:**

Parts used in this lesson:

| Large mechanical gripper (semi-assembled) ×1 | 9G servo (180°, with cross arm) ×1 | 3D-printed soccer (31.25 mm) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_13.png) | ![](../media/kit_27.png) |
| Gripper launch sleeves (left and right) ×1 | 8×16 LED dot matrix ×1 | DRV8835 motor expansion board ×1 |
| ![](../media/kit_07.png) | ![](../media/kit_06.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 2.4 GHz router or phone hotspot ×1 |  |
| ![](../media/kit_03.png) | ![](media/wifi.png) |  |

**⚠️The gripper and related parts were installed in Chapter 2; the soccer ball is supplied in the kit, not installed. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. Experiment 2 also needs a 2.4 GHz Wi-Fi hotspot. For the complete kit, see the parts list in Section 1.4.**

**Gripper assembly steps (Experiment 2)**
![](media/IMG_9130.jpg)

![](media/IMG_9130-2.jpg)

![](media/IMG_9130-3.jpg)

#### **6.3 Experiment 1: Gripper Control and Grabbing**

A gripper is mounted on the front of the car: two 3D-printed jaws driven by a 9G servo, with only two postures — closed at 65° and open at 125° — and the later object grabbing and ball kicking both rely on these two angles. Open and close it a few times while it is still empty, see what opening each angle gives, then put something in and try holding it.

##### **6.3.1 Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Closes to 65°, the jaws fully shut |
| 65° → 125° | Opens, in about 0.9 s |
| At 125° | Pauses 0.5 s |
| 125° → 65° | Closes, in about 0.9 s |
| Loop | Opens and closes continuously |

![](media/A9.gif)

##### **6.3.2 Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

STEP_MS = 15               # Delay for each degree of rotation, smaller is faster
CLAW_OPEN = 125
CLAW_CLOSE = 65

car = MiniTrackedTankRobot()

# This lesson only moves the gripper, but the motors and the pan-tilt still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating pan-tilt signal picks up interference from the gripper PWM
car.Motor_init()
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

car.Claw_init(11)
car.Claw_set_angle(CLAW_CLOSE)
time.sleep(1)

while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):     # 65 deg -> 125 deg: open
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1): # 125 deg -> 65 deg: close
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **6.3.3 Flowchart:**

The gripper has no branches, just a four-beat cycle: open, wait, close, wait. The waiting time decides whether the motion is easy to see.

![](media/gripper_flow.png)

##### **6.3.4 Code Explanation:**

**(1) Hold the other parts; park the claw at 65 degrees**

```python
# This lesson only moves the gripper, but the motors and the pan-tilt still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating pan-tilt signal picks up interference from the gripper PWM
car.Motor_init()
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)

car.Claw_init(11)
car.Claw_set_angle(CLAW_CLOSE)
time.sleep(1)
```

The roles are reversed from Lesson 5: the claw is the actor, so motors and pan must be fixed. `car.Motor_init()` plus `car.stop_motor()` prevents the floating right wheel from turning; `car.Servo_init(42)` plus `car.Servo_set_angle(90)` holds the pan still. `car.Claw_set_angle(CLAW_CLOSE)` parks the jaws at 65 degrees, the mechanical closed position — never write 0, which is a hard stop where the gears keep pushing and strip.

**(2) Open and close one degree at a time**

```python
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):     # 65 deg -> 125 deg: open
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1): # 125 deg -> 65 deg: close
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

`range(CLAW_CLOSE, CLAW_OPEN + 1)` needs the +1 to include 125, and `range(CLAW_OPEN, CLAW_CLOSE - 1, -1)` needs the -1 to include 65; each direction steps one degree with 15 ms between commands. Opening slowly gives the ball time to roll into the claw — commanding 125 directly snaps the jaws before the ball arrives; closing slowly likewise avoids flicking it out. Grip comes from stall torque, so a smaller angle will not grip harder, only grind the gears.

#### **6.4 Experiment 2: DIY Soccer Competition Car**

![](media/IMG_9128.jpg)

One car, a 3D-printed ball and a goal make a match — and if a friend has a car too, you can play it as a head-to-head competition. What we are building is not just a car that runs but a car that plays: the score is on the screen, the matrix jumps to a smiley when a goal is scored, it returns to standby three seconds later, and the score can be cleared and restarted at any time.

##### **6.4.1 Expected Behavior:**

The Shell prints `Soccer car ready` and the matrix shows the two square eyes (standby).

| Action | dot matrix | Web page |
| --- | --- | --- |
| Press an arrow | Unchanged (standby eyes) | Car moves |
| Press **Carry** | Unchanged | Gripper opens, ready to cup the ball |
| Press **Shoot** | Unchanged | Gripper closes, ball is squeezed out |
| Press **Score a goal** | Smiley immediately, back to eyes after 3 s | Score +1, shows **Goal!** |
| Press **Reset score** | Unchanged | Score back to 0 |

![](media/A16.gif)

![](media/A16-1.jpg)

How a match is actually played:

1. Press **Carry** to open the gripper and cup the ball into it.
2. Drive the ball in front of the goal with the arrows and line it up.
3. Press **Shoot** and the gripper closes to squeeze the ball out.
4. Once the ball crosses the goal line, press **Score a goal** to add a point and celebrate on the matrix.

In a match the two actions have different goals. **Carry** only opens the jaws to make a pocket; the ball is lined up afterwards with the direction keys, so the opening needs to be fully open and ready, not paced. **Shoot** must snap the jaws shut to push the ball out toward the goal — closing slowly would cradle the ball and leave it at your feet, and the stored energy of a fast close is what sends it forward. The 15 ms per-degree delay is therefore kept in the gripper demo and left out of the soccer sketch. If the ball veers sideways, aim the nose square at the goal first: the jaws close inward, and an uneven grip on an angled ball pushes it to one side.

##### **6.4.2 Test Code:**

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

CLAW_OPEN = 125            # Open: the ball sits inside the gripper
CLAW_CLOSE = 65            # Closed: the ball is squeezed out

FACE_EYES = 0
FACE_SMILE = 1

eyes = bytes([
    0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
    0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

INDEX_HTML = """<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Mini Tracked Tank Robot V4.0 - Soccer Car</title>
<style>
body{font-family:-apple-system,"Microsoft YaHei",sans-serif;text-align:center;
     background:#f2f3f5;margin:0;padding:14px}
.card{background:#fff;border-radius:14px;padding:14px;max-width:420px;margin:0 auto 12px}
h2{margin:2px 0 12px;font-size:19px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:9px}
button{height:66px;font-size:22px;border:none;border-radius:14px;color:#fff;
       user-select:none;-webkit-tap-highlight-color:transparent;touch-action:none}
.f{background:#4caf50}.b{background:#f44336}.l{background:#ff9800}
.r{background:#2196f3}.s{background:#607d8b}
.g{background:#009688}.w{background:#ff5722}.k{background:#795548}
.blank{background:transparent}
.score{font-size:40px;font-weight:700;color:#e53935;margin:6px 0}
p{font-size:13px;color:#888;margin:8px 0 0}
</style></head><body>

<div class="card">
<h2>Score</h2>
<div class="score" id="sc">0</div>
<p id="st">Hold a direction button to drive</p>
</div>

<div class="card">
<h2>Driving</h2>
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
</div>

<div class="card">
<h2>Claw</h2>
<div class="grid" style="grid-template-columns:repeat(2,1fr)">
<button class="g" onclick="go('carry')">Carry</button>
<button class="w" onclick="go('shoot')">Shoot</button>
</div>
<div class="grid" style="grid-template-columns:repeat(2,1fr);margin-top:9px">
<button class="k" onclick="go('goal')">Score a goal</button>
<button class="k" onclick="go('reset')">Reset score</button>
</div>
<p>Press "Carry" to open the gripper and hold the ball; press "Shoot" to close the gripper and squeeze the ball out</p>
</div>

<script>
function go(d){
  fetch('/cmd?d='+d).then(function(r){return r.text();}).then(function(t){
    if(t.indexOf(',')>0){
      var a=t.split(',');
      document.getElementById('sc').innerText=a[0];
      document.getElementById('st').innerText=a[1];
    }
  }).catch(function(){});
}
function tick(){
  fetch('/score').then(function(r){return r.text();}).then(function(t){
    document.getElementById('sc').innerText=t.split(',')[0];
  }).catch(function(){});
}
setInterval(tick,1000);
</script>
</body></html>"""

car = MiniTrackedTankRobot()
car.Motor_init()
car.Claw_init(11)
car.Matrix_init(9, 8)
car.Claw_set_angle(CLAW_OPEN)
car.stop_motor()

score = 0
last_cmd = time.ticks_ms()
smile_until = 0
cur_face = -1


def show_face(face):
    # Only refresh the display when the face changes, so the bus is not used constantly
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


def face_name():
    return 'Goal!' if cur_face == FACE_SMILE else 'Standby'


def run_cmd(d):
    # Return "score,state" so one web request refreshes both fields
    global score, last_cmd, smile_until

    last_cmd = time.ticks_ms()

    if d == 'f':
        car.forward(SPEED_RUN, SPEED_RUN)
    elif d == 'b':
        car.back(SPEED_RUN, SPEED_RUN)
    elif d == 'l':
        car.left(SPEED_TURN, SPEED_TURN)
    elif d == 'r':
        car.right(SPEED_TURN, SPEED_TURN)
    elif d == 'carry':
        car.Claw_set_angle(CLAW_OPEN)
    elif d == 'shoot':
        car.Claw_set_angle(CLAW_CLOSE)
    elif d == 'goal':
        score += 1
        show_face(FACE_SMILE)
        smile_until = time.ticks_ms() + 3000
    elif d == 'reset':
        score = 0
    else:
        car.stop_motor()

    return '{},{}'.format(score, face_name())


def on_index(params):
    return INDEX_HTML


def on_cmd(params):
    return run_cmd(params.get('d', 's'))


def on_score(params):
    return '{},{}'.format(score, face_name())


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

show_face(FACE_EYES)

server = WebServer(80)
server.route('/', on_index)
server.route('/cmd', on_cmd)
server.route('/score', on_score)

print('Soccer car ready')

while True:
    server.handle()

    # Stop when no command arrives in time
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()

    # Return to the standby face 3 seconds after the smile
    if smile_until != 0 and time.ticks_diff(time.ticks_ms(), smile_until) > 0:
        smile_until = 0
        show_face(FACE_EYES)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **6.4.3 Flowchart:**

The page sends commands, the board executes them and reports the score and the expression back to the page, forming a closed loop:

![](media/soccer_flow.png)

##### **6.4.4 Code Explanation:**

**(1) Web: one request refreshes two fields, plus a poll each second**

```javascript
function go(d){
  fetch('/cmd?d='+d).then(function(r){return r.text();}).then(function(t){
    if(t.indexOf(',')>0){
      var a=t.split(',');
      document.getElementById('sc').innerText=a[0];
      document.getElementById('st').innerText=a[1];
    }
  }).catch(function(){});
}
function tick(){
  fetch('/score').then(function(r){return r.text();}).then(function(t){
    document.getElementById('sc').innerText=t.split(',')[0];
  }).catch(function(){});
}
setInterval(tick,1000);
```

The page uses `fetch` instead of reloading: direction buttons send an action on `onpointerdown` and stop (`go('s')`) on `onpointerup`, so it is press-to-drive, release-to-stop. `go()` splits the returned `score,status` on the comma and updates both fields from one request. `tick()` polls `/score` every second so a score changed elsewhere still appears on the phone — remove the timer and the score only changes when you press a button yourself.

**(2) Write the display only when the expression changes**

```python
def show_face(face):
    # Only refresh the display when the face changes, so the bus is not used constantly
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


def face_name():
    return 'Goal!' if cur_face == FACE_SMILE else 'Standby'
```

`cur_face` remembers what is on the panel; identical calls return immediately. The main loop runs many times a second, and writing every time would occupy the display bus continuously and cause flicker. `face_name()` turns the expression number into the Chinese status text sent with the score.

**(3) Execute and report in one function**

```python
def run_cmd(d):
    # Return "score,state" so one web request refreshes both fields
    global score, last_cmd, smile_until

    last_cmd = time.ticks_ms()

    if d == 'f':
        car.forward(SPEED_RUN, SPEED_RUN)
    elif d == 'b':
        car.back(SPEED_RUN, SPEED_RUN)
    elif d == 'l':
        car.left(SPEED_TURN, SPEED_TURN)
    elif d == 'r':
        car.right(SPEED_TURN, SPEED_TURN)
    elif d == 'carry':
        car.Claw_set_angle(CLAW_OPEN)
    elif d == 'shoot':
        car.Claw_set_angle(CLAW_CLOSE)
    elif d == 'goal':
        score += 1
        show_face(FACE_SMILE)
        smile_until = time.ticks_ms() + 3000
    elif d == 'reset':
        score = 0
    else:
        car.stop_motor()

    return '{},{}'.format(score, face_name())
```

`f/b/l/r` drive; `carry/shoot` only change the claw angle — the ball is squeezed out by the jaws, not hit by the motors; `goal` increments the score, lights the smile and records a time three seconds ahead; everything else, including the release `s`, stops. `last_cmd` is refreshed at the top so any instruction counts as 'still connected'. The return string format is agreed with `go()` in the page — change the separator on both sides together.

**(4) Two background jobs use timestamps, not delays**

```python
while True:
    server.handle()

    # Stop when no command arrives in time
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()

    # Return to the standby face 3 seconds after the smile
    if smile_until != 0 and time.ticks_diff(time.ticks_ms(), smile_until) > 0:
        smile_until = 0
        show_face(FACE_EYES)
```

`server.handle()` must run every iteration or the page is dead. The other two jobs record an expiry time and check it in the loop: the timeout uses `ticks_diff()` since the last command, and the smile checks `smile_until`. Do not write `sleep(3)` to wait out the smile — for those three seconds every button on the page would be ignored. Clearing `smile_until` on expiry marks that no celebration is pending.

#### **6.5 Parameters:**

| Item | Parameter |
| --- | --- |
| Signal pin | IO11 |
| Control signal | 50 Hz, 500–2500 µs |
| Closed / open angle | 65° / 125° |
| Score API | `/score` returns **score,state** |
| dot matrix | CLK = IO9, DIN = IO8 |

#### **6.6 Wiring:**

Shared gripper wiring for both experiments:

| Servo wire | Color (typical) | Connects to |
| --- | --- | --- |
| Signal | orange / yellow | IO11 |
| Power | red | 5V |
| Ground | brown / black | GND |

Experiment 2 also connects the wheel motors and the dot matrix:

| Module | Pin | Development board GPIO |
| --- | --- | :---: |
| Left wheel AIN / AEN | direction / speed | IO38 / IO21 |
| Right wheel BIN / BEN | direction / speed | IO40 / IO41 |
| dot matrix | CLK / DIN | IO9 / IO8 |

![](media/7201.png)

**Experiment 1:**

![](media/PRO9.png)

**Experiment 2:**

![](media/PRO16.png)

#### **6.7 Troubleshooting:**

##### **6.7.1 Experiment: Gripper Control and Grabbing**

(1) The Shell reports `NameError: name 'CLAW_OPEN' isn't defined`, which means an angle constant is being used before it is defined at the top; add `CLAW_OPEN = 125` and `CLAW_CLOSE = 65` above the code that uses them.

(2) The jaws do nothing at all at power-on. First check whether the gripper servo signal wire is on IO11 — `car.Claw_init(11)` recognizes only that pin, so a wrong pin or a missing connection means the jaws will not move.

(3) Running the code reports `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library is not on the board; use Thonny's **Save to board** to put the library file into the `lib/` directory and run it again.

(4) The opening is not wide enough to cup the object. Raise `CLAW_OPEN` from 125, say to 135, so the opening is wider and catching the ball is easier; above 150 the fingers reach the open limit. `CLAW_CLOSE` is already at 65 — a weak hold means the servo lacks torque, and pushing the angle lower only makes the servo strain and heat up.

##### **6.7.2 Experiment: DIY Soccer Competition Car**

**If the Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Have the credentials been changed?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you run it, it will certainly not connect; change them to your own router's name and password.

(2) **Nothing at all in the Shell.** Press the RESET button on the board and try again; the previous program may be stuck.

![](media/RESET.png)

(3) **The Shell keeps printing dots and never gets an IP.** The Wi-Fi connection failed. The router must be **2.4 GHz**; the board does not support 5 GHz, and if you have no 2.4 GHz network, turn on your phone's hotspot (hotspots default to 2.4 GHz).

(4) **An IP appears but the page will not open.** The address needs `http://`, and the IP must be the one the Shell printed; the phone has to be on the same Wi-Fi, and the first three parts of both IPs must match.

(5) **Same subnet, still will not open.** Go into the router settings and turn off **AP isolation**; with it on, devices on the same Wi-Fi cannot reach each other.

(6) An `ImportError` right after starting, saying `mini_tracked_tank_robot` or `mini_tracked_tank_robot_web` cannot be found, means the library files are not in the board's `lib/` directory. Use Thonny to save both files into `lib/` on the board's file system, then **Run/Save to the board** and the error goes away.

(7) If the ball goes off to the side when you shoot, the front of the car is not square to the goal — the gripper closes inward, so an uneven load on the two sides pushes the ball to one side. Reverse and adjust the angle, then shoot once you are lined up.

(8) If the gripper does not open and close properly, check that `CLAW_OPEN = 125` and `CLAW_CLOSE = 65` have not been changed; a `NameError` after you add your own code usually means one of these two is used before it is defined, so check the parameter section again.
