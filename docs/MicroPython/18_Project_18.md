### Project 18: AI Vision Module: Camera Line Tracking

#### **1. Introduction:**

![](media/intro_18.jpg)

Lesson 7 followed the line with five infrared probes mounted close to the ground; here the eyes are lifted — a camera aimed at the ground sees the line a dozen centimetres ahead, further than probes mounted down low, so the car can start steering earlier. This lesson keeps the line steady by working from the offset the camera reports.


#### **2. Parts List:**
Components used in this lesson:

| TinyVision AI vision camera ×1 | DRV8835 motor expansion board ×1 | Mini Tracked Tank Robot chassis kit ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |  |
| ![](../media/kit_06.png) | ![](../media/kit_03.png) |  |

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Recognition mode | `line` |
| Return format | `LINE:offset,angle,valid` |
| Valid flag | 5 = line recognized |
| Straight-line base speed | 130 |
| Search timeout | 600 ms |
| Control period | 5 ms |

#### **4. Wiring:**

| Vision module | Controller | Description |
| --- | :---: | --- |
| TX | IO18 | Returns the offset data |
| RX | IO17 | Receives the mode commands |
| VCC / GND | 5V / GND | Power supply and common ground |

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| Matrix CLK / DIN | IO9 / IO8 |


**Mounting method A:**

![](media/A-1.png)

![](media/A-2.png)

![](media/A-3.png)

![](media/A-4.png)

![](media/IMG_9076.jpg)

![](media/A-6.png)

#### **5. Flowchart:**

Having a line and having lost it are two completely different paths, and **the valid flag** decides which one is taken:

![](media/camera_line_flow.png)

#### **6. Test Code:**

```python
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

BASE_SPEED = 130           # Base speed for driving straight
KP = 0.4                   # Proportional gain
KD = 0.6                   # Derivative gain, damps overshoot
TURN_MAX = 90              # Maximum correction on one side
D_MAX = 50                 # Derivative term limit

SEARCH_SPEED = 90          # Search rotation speed
SEARCH_DEAD = 15           # Search dead zone
LOST_TIMEOUT = 600         # Line search timeout (ms)

LINE_OK = 5                # A value of 5 in the module's third field means the line is detected

DEBUG = False              # Debug switch: set to True to print the line data reported by the vision module

FACE_EYES = 0
FACE_SMILE = 1
FACE_SURPRISE = 2
FACE_SAD = 3

eyes = bytes([
    0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
    0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])
surprise = bytes([
    0x00, 0x00, 0x00, 0x00, 0x3E, 0x3E, 0x00, 0xC0,
    0xC0, 0x00, 0x3E, 0x3E, 0x00, 0x00, 0x00, 0x00
])
sad = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x08, 0x80, 0x40,
    0x40, 0x80, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00
])

car = MiniTrackedTankRobot()
car.Motor_init()
car.Matrix_init(9, 8)
car.stop_motor()

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.LINE)

cur_face = -1
last_error = 0
has_last = False
lost_start = 0
dbg_prev = None            # Last printed line data, printed once per new sample


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    elif face == FACE_SMILE:
        car.Matrix_display(smile)
    elif face == FACE_SURPRISE:
        car.Matrix_display(surprise)
    else:
        car.Matrix_display(sad)


show_face(FACE_EYES)
time.sleep(1)              # Wait for the module to finish switching mode

while True:
    cam.read()

    offset = cam.lineOffset()      # Negative means the line is on the left, positive on the right
    valid = cam.lineValid()

    if DEBUG:
        cur = (offset, valid, cam.lineAngle())
        if cur != dbg_prev:
            print('Line data: offset=%d angle=%d valid=%d' % (cur[0], cur[2], cur[1]))
            dbg_prev = cur

    if valid == LINE_OK:
        # Line detected: convert the PD output into a speed difference
        lost_start = 0
        show_face(FACE_SMILE)

        error = offset

        d_error = 0
        if has_last:
            d_error = error - last_error
            if d_error > D_MAX:
                d_error = D_MAX
            elif d_error < -D_MAX:
                d_error = -D_MAX

        correction = int(error * KP + d_error * KD)

        if correction > TURN_MAX:
            correction = TURN_MAX
        elif correction < -TURN_MAX:
            correction = -TURN_MAX

        car.drive(BASE_SPEED + correction, BASE_SPEED - correction)

        last_error = error
        has_last = True

    else:
        # Line lost: search in the direction of the last offset
        if lost_start == 0:
            lost_start = time.ticks_ms()

        if time.ticks_diff(time.ticks_ms(), lost_start) < LOST_TIMEOUT:
            show_face(FACE_SURPRISE)
            if last_error > SEARCH_DEAD:
                car.drive(SEARCH_SPEED, -SEARCH_SPEED)     # The line was on the right
            elif last_error < -SEARCH_DEAD:
                car.drive(-SEARCH_SPEED, SEARCH_SPEED)     # The line was on the left
            else:
                car.stop_motor()                           # Direction unknown
        else:
            show_face(FACE_SAD)
            car.stop_motor()

    time.sleep_ms(5)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `aicam.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Code Explanation:**

**(1) offset has a value even when it is not trustworthy**

```python
while True:
    cam.read()

    offset = cam.lineOffset()      # Negative means the line is on the left, positive on the right
    valid = cam.lineValid()
```

`offset` is the line's horizontal deviation from the image center, negative left and positive right; `valid` says whether the frame actually saw a line. Both must be checked separately: with no line the module still returns an offset (a leftover or zero), so trusting it alone treats 'no line' as a line. `cam.lineAngle()` is only used by the debug print; control uses `offset` alone.

**(2) PD and two limits**

```python
        error = offset

        d_error = 0
        if has_last:
            d_error = error - last_error
            if d_error > D_MAX:
                d_error = D_MAX
            elif d_error < -D_MAX:
                d_error = -D_MAX

        correction = int(error * KP + d_error * KD)

        if correction > TURN_MAX:
            correction = TURN_MAX
        elif correction < -TURN_MAX:
            correction = -TURN_MAX

        car.drive(BASE_SPEED + correction, BASE_SPEED - correction)

        last_error = error
        has_last = True
```

The P term `error * KP` says 'fix this much for this much error' — line to the right means speed up the left wheel and slow the right. The D term is how much this frame's error changed from the last; as the error closes quickly it opposes the correction and stops the car overshooting and oscillating. `has_last` skips D on frame one, whose initial error of zero would invent a large derivative and snap the car sideways; `D_MAX` limits camera jumps. `TURN_MAX` keeps a single wheel from being pushed to its limit and slipping. `car.drive(BASE + correction, BASE - correction)` keeps the sum of both speeds constant and changes only the difference, producing a smooth arc; `last_error` is stored for the next frame.

**(3) Lost line: search by remembered error, stop in the dead zone**

```python
    else:
        # Line lost: search in the direction of the last offset
        if lost_start == 0:
            lost_start = time.ticks_ms()

        if time.ticks_diff(time.ticks_ms(), lost_start) < LOST_TIMEOUT:
            show_face(FACE_SURPRISE)
            if last_error > SEARCH_DEAD:
                car.drive(SEARCH_SPEED, -SEARCH_SPEED)     # The line was on the right
            elif last_error < -SEARCH_DEAD:
                car.drive(-SEARCH_SPEED, SEARCH_SPEED)     # The line was on the left
            else:
                car.stop_motor()                           # Direction unknown
        else:
            show_face(FACE_SAD)
            car.stop_motor()
```

Losing the line does not stop the car immediately: `last_error` remembers which side it was on and the wheels counter-rotate to search that way for up to 600 ms. Inside `SEARCH_DEAD` (+/-15) the direction is too uncertain and blind turning makes it worse, so the car stops. After 600 ms it stops for good and shows the sad face — shorter than lesson 7's 1500 ms because the camera sees the line from centimeters away and the car is already past the end by then.

**(4) 5 ms is the control period**

```python
    time.sleep_ms(5)
```

`sleep_ms(5)` sets a 200 Hz loop; too long and the car cannot follow a curve, too short and CPU is wasted. `KP` and `KD` were tuned for this period, so changing it means retuning them.

#### **8. Expected Behavior:**
![](media/A18.gif)

Tune in this order:

1. **Tune KP first.** Set KD to 0 and raise KP from 0.2 until the car follows the line but weaves through the curves.
2. **Then add KD.** Start at 0.3 and watch whether the weaving settles. Too much KD and the car shakes — every correction is too violent, like a twitch.
3. **Tune the speed last.** Raise `BASE_SPEED` from 130 to 150; if the car runs wide in the curves, the speed exceeds what the field of view can cover, so bring it back.

Camera line following is far more sensitive to light than infrared. Reflections off the floor and the edges of shadows can all be taken for the line. Test under even incandescent light or daylight, and do not run it next to a window with strong reflections.

#### **9. Troubleshooting:**

(1) An `ImportError` as soon as it starts, saying `aicam` or `mini_tracked_tank_robot` cannot be found, means the library files are not in the board's `lib/`. Use Thonny to save `aicam.py` and `mini_tracked_tank_robot.py` into the `lib/` directory on the board's file system, then run it again.

(2) If `AiCam` hangs on initialization and no picture data arrives in the Shell, check the wiring first: the vision module's TX to IO18 and RX to IO17, the two wires crossed, at 9600 baud. A module that does not respond at all shows up as `OSError: [Errno 19] ENODEV`, which is almost always a loose or reversed wire — sort that out and **Run/Save to the board** again.

(3) If the car weaves and swings left and right through the curves, tune `KP` and `KD`. The current values are `KP = 0.4` and `KD = 0.6`: hold KD and lower KP until the car follows the line, then add KD to settle the weaving; too much KD makes the car shiver like a twitch, so back off a little.

(4) If it keeps losing the line and cannot find it again, look at `SEARCH_DEAD = 15`, `SEARCH_SPEED = 90` and `LOST_TIMEOUT = 600`: too small a dead zone and the car searches back and forth, too short a timeout and it simply stops. Reflections off the floor and shadow edges are also often taken for the line, so test under even white light.
