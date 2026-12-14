### Project 19: AI Vision Module: Face Following

#### **1. Introduction:**

![](media/intro_19.jpg)

Stand in front of the car and it turns to look at you; walk to the left and it turns left; step away and it follows. Lesson 5 followed with ultrasound, which only knew the distance; with a camera we also know which side of the picture you are on. This lesson turns the face coordinate into the speed difference between the two wheels.


#### **2. Parts List:**
Components used in this lesson:

| TinyVision AI vision camera ×1 | 9G servo (180°) ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_13.png) | ![](../media/kit_04.png) |
| Mini Tracked Tank Robot chassis kit ×1 | 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_02.png) | ![](../media/kit_06.png) | ![](../media/kit_03.png) |

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Recognition mode | `face` |
| Return format | `FACE:x,y` |
| Following speed | 100 |
| Calibration frames | 20 |
| Stop delay after loss | 300 ms |
| Pan-tilt angle | 90° (fixed, not used for following) |

#### **4. Wiring:**

This lesson goes back to mounting method B: the module sits on the pan-tilt with the lens facing straight ahead and is locked together with the pan-tilt bracket as described in Chapter 2. At the start of the program `car.Servo_set_angle(PAN_CENTER)` turns the pan-tilt to 90° and leaves it there, and left/right following is left to the speed difference between the two wheels — whichever side of the picture the target is on, that is the side the car corrects towards.


| Vision module | Controller | Description |
| --- | :---: | --- |
| TX | IO18 | Returns the face coordinates |
| RX | IO17 | Receives the mode commands |
| VCC / GND | 5V / GND | Power supply and common ground |

| Signal | Controller GPIO |
| --- | :---: |
| Pan-tilt servo | IO42 (fixed at 90°) |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| Matrix CLK / DIN | IO9 / IO8 |


**Mounting method B:**

![](media/A-1.png)

![](media/B-2.png)

![](media/IMG_9095.jpg)

![](media/B-3.png)

#### **5. Flowchart:**

Calibrate 20 frames first after power-on, and only start following when calibration is done:

![](media/face_follow_flow.png)

#### **6. Test Code:**

```python
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

PAN_CENTER = 90
FOLLOW_SPEED = 100         # Following speed
KP = 0.5                   # Proportional gain
TURN_MAX = 80              # Maximum correction on one side
DEAD_ZONE = 8              # Alignment dead zone
CALI_FRAMES = 20           # Number of calibration frames
LOST_STOP = 300            # Lost target timeout (ms)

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

car = MiniTrackedTankRobot()
car.Motor_init()
car.Servo_init(42)
car.Matrix_init(9, 8)

car.Servo_set_angle(PAN_CENTER)
car.stop_motor()

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.FACE)

cur_face = -1
center_x = -1              # Calibrated center, -1 means not calibrated yet
sum_x = 0
cali_count = 0
last_seen = 0


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


show_face(FACE_EYES)
time.sleep_ms(500)         # Wait for the module to finish switching mode

while True:
    cam.read()

    if not cam.faceDetected():
        # No face: stop after the timeout
        show_face(FACE_EYES)
        if time.ticks_diff(time.ticks_ms(), last_seen) > LOST_STOP:
            car.stop_motor()
        time.sleep_ms(20)
        continue

    last_seen = time.ticks_ms()
    show_face(FACE_SMILE)

    x = cam.faceX()

    # Calibrate straight ahead at power-on: average the X value of the first 20 frames
    if center_x < 0:
        sum_x += x
        cali_count += 1
        car.stop_motor()       # Stay still while calibrating

        if cali_count >= CALI_FRAMES:
            center_x = sum_x // cali_count
            print('Frame center locked: ', center_x)

        time.sleep_ms(20)
        continue

    # Following: convert the offset into a speed difference
    err = x - center_x         # Positive means right, negative means left

    if -DEAD_ZONE <= err <= DEAD_ZONE:
        car.forward(FOLLOW_SPEED, FOLLOW_SPEED)
    else:
        correction = int(err * KP)
        if correction > TURN_MAX:
            correction = TURN_MAX
        elif correction < -TURN_MAX:
            correction = -TURN_MAX
        car.drive(FOLLOW_SPEED + correction, FOLLOW_SPEED - correction)

    time.sleep_ms(20)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `aicam.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Expected Behavior:**
> The tests for this project used an AI face image; when you test it yourself, a photo of your own face will be recognized too.

![](media/A19.gif)

#### **8. Code Explanation:**

**(1) Do not stop instantly when the face is lost**

```python
while True:
    cam.read()

    if not cam.faceDetected():
        # No face: stop after the timeout
        show_face(FACE_EYES)
        if time.ticks_diff(time.ticks_ms(), last_seen) > LOST_STOP:
            car.stop_motor()
        time.sleep_ms(20)
        continue
```

Missing a face briefly is normal — the head turns or light changes — and stopping immediately makes the car lurch forward in steps. A 300 ms grace period filters almost all of it; during that window no command is issued, so the motors keep the previous speed. `show_face()` sits outside the timeout check so the expression changes at once, and `continue` skips calibration and following. Use `ticks_diff()` rather than subtraction: `ticks_ms()` wraps after days of operation and a direct difference would become a huge positive number, stopping the car for no reason.

**(2) Calibrate the center from the first 20 frames**

```python
    # Calibrate straight ahead at power-on: average the X value of the first 20 frames
    if center_x < 0:
        sum_x += x
        cali_count += 1
        car.stop_motor()       # Stay still while calibrating

        if cali_count >= CALI_FRAMES:
            center_x = sum_x // cali_count
            print('Frame center locked: ', center_x)

        time.sleep_ms(20)
        continue
```

Face X has no standard range — some firmware uses 0-100, others 0-320 pixels — so hard-coding the center breaks with another module; the pan at 90 degrees is not necessarily the image center either. Have a person stand straight ahead and average the first 20 frames, about 0.4 s, enough to filter single-frame jitter. `//` is integer division, cheaper in MicroPython and fine for a coordinate. `center_x < 0` doubles as 'not calibrated yet'; during calibration the car stops and skips following.

**(3) Dead zone and clamped differential**

```python
    # Following: convert the offset into a speed difference
    err = x - center_x         # Positive means right, negative means left

    if -DEAD_ZONE <= err <= DEAD_ZONE:
        car.forward(FOLLOW_SPEED, FOLLOW_SPEED)
    else:
        correction = int(err * KP)
        if correction > TURN_MAX:
            correction = TURN_MAX
        elif correction < -TURN_MAX:
            correction = -TURN_MAX
        car.drive(FOLLOW_SPEED + correction, FOLLOW_SPEED - correction)
```

Face coordinates jitter by about +/-3 pixels even with a still person; `DEAD_ZONE = 8` absorbs that noise so the car does not keep nudging without moving. Positive `err` means the person is right of center and the nose is left, so adding to the left wheel and subtracting from the right turns back. `TURN_MAX = 80` leaves margin under the base speed of 100 — a larger correction reverses a wheel — so the car curves rather than pivots. `int()` truncates toward zero and slightly weakens the correction; raise `KP` rather than expecting rounding to help.

**(4) 50 Hz, and the difference from line tracking**

```python
        time.sleep_ms(20)
```

20 ms per iteration is 50 Hz, close to the face detector's frame rate; faster rereads the same frame, slower cannot follow a walking person. The skeleton matches lesson 18, but a lost line is searched for because a line does not move, whereas a lost person is stopped: chasing someone who walked away is unsafe.

#### **9. Troubleshooting:**

(1) If no face coordinates can be read in the Shell and `AiCam` does not respond when initialized, check the vision module wiring first: TX to IO18, RX to IO17, crossed, at 9600 baud. A module that does not respond at all shows up as `OSError: [Errno 19] ENODEV` — check that the wire is not loose or reversed, then **Run/Save to the board** again.

(2) If the car follows too eagerly and sways left and right, lower `KP = 0.5` to 0.3, or raise `DEAD_ZONE = 8` to 15 — a slightly bigger dead zone stops the shivering. If instead it only moves sluggishly after the person has gone, raise KP to 0.8 or `FOLLOW_SPEED = 100` to 130.

(3) Do not skip the calibration step. Stand still in front of the lens and only walk around after the Shell prints **Frame center locked**; if you sway while calibrating the center value is off and the car will keep looking at you sideways afterwards.

(4) If the car keeps charging forward after the person leaves the picture, note that `LOST_STOP = 300` is the number of milliseconds before it stops after losing the face — lower it if the stop feels too slow.
