### Lesson 12: TinyVision AI vision camera - Face Following

![](media/intro_19.jpg)

Stand in front of the car and it turns to look at you; walk to the left and it turns left; step away and it follows. Lesson 3 followed with ultrasound, which only knew the distance; with a camera we also know which side of the picture you are on. This lesson turns the face coordinate into the speed difference between the two wheels.

#### **12.1 Expected Behavior:**

- **Mounting B:** the lens faces forward. Refit the module as shown in the installation chapter before this experiment.

Stand about 30–50 cm in front of the car with the lens facing you (Mounting B) and wait for the dot matrix to settle. The car turns toward your face and follows when you step sideways; cover your face briefly and it keeps its heading for 300 ms before stopping. Success means it tracks you without jerking and stops when you leave. The GIF below shows a typical run.

-  **Note:** The tests for this project used an AI face image; when you test it yourself, a photo of your own face will be recognized too.

![](media/A19.gif)

#### **12.2 Test Code:**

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

#### **12.3 Flowchart:**

Calibrate 20 frames first after power-on, and only start following when calibration is done:

![](media/face_follow_flow.png)

#### **12.4 Code Explanation:**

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

**(4) 50 Hz, and the difference from line-tracking**

```python
        time.sleep_ms(20)
```

20 ms per iteration is 50 Hz, close to the face detector's frame rate; faster rereads the same frame, slower cannot follow a walking person. The skeleton matches Lesson 11, but a lost line is searched for because a line does not move, whereas a lost person is stopped: chasing someone who walked away is unsafe.

#### **12.5 Troubleshooting:**

##### **12.5.1 Experiment: Face Following**

(1) If no face coordinates can be read in the Shell and `AiCam` does not respond when initialized, check the TinyVision AI vision camera wiring first: TX to IO18, RX to IO17, crossed, at 9600 baud. A module that does not respond at all shows up as `OSError: [Errno 19] ENODEV` — check that the wire is not loose or reversed, then **Run/Save to the board** again.

(2) If the car follows too eagerly and sways left and right, lower `KP = 0.5` to 0.3, or raise `DEAD_ZONE = 8` to 15 — a slightly bigger dead zone stops the shivering. If instead it only moves sluggishly after the person has gone, raise KP to 0.8 or `FOLLOW_SPEED = 100` to 130.

(3) Do not skip the calibration step. Stand still in front of the lens and only walk around after the Shell prints **Frame center locked**; if you sway while calibrating the center value is off and the car will keep looking at you sideways afterwards.

(4) If the car keeps charging forward after the person leaves the picture, note that `LOST_STOP = 300` is the number of milliseconds before it stops after losing the face — lower it if the stop feels too slow.
