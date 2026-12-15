### Lesson 9: AI Vision Module

#### **9.1 Introduction:**

![](media/lesson_intro_09.jpg)

Until now the car has felt its way with sound. From here it truly sees. The TinyVision camera on the pan-tilt has its own processor and sends back a single word instead of a picture — RED, LINE, FACE or QR. Four experiments, four superpowers: sort by colour (Experiment 1), follow a line by sight (Experiment 2), chase a face (Experiment 3), and read QR task cards (Experiment 4).

#### **9.2 Parts List:**

Components used in this lesson:

| TinyVision AI vision camera ×1 | 9G servo (180°) ×2 | Large mechanical gripper (partly assembled) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_13.png) | ![](../media/kit_08.png) |
| 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The red and yellow building blocks used in this course need to be prepared by yourself!**

**Mounting A:**

![](media/A-1.png)

![](media/A-2.png)

![](media/A-3.png)

![](media/A-4.png)

![](media/IMG_9076.jpg)

![](media/A-6.png)

TX must cross over to RX: a serial link has one talker and one listener, so the transmitting pin on one end goes to the receiving pin on the other. Wired TX-to-TX, two transmitters drive against each other and both receivers float, so neither direction delivers data and every mode command fails. The tell-tale sign is the serial monitor printing **发送 -> MODE:COLOR** with no response.

Experiments 3 and 4 switch to mounting B: the module stays on the pan-tilt and the start-up code turns the servo to 90° to level the lens, after which it no longer moves; the lens faces forward and you hold the target up to it. The UART wiring is identical for both mountings, so nothing needs rewiring when the orientation changes.

**Mounting B:**

![](media/A-1.png)

![](media/B-2.png)

![](media/IMG_9095.jpg)

![](media/B-3.png)

#### **9.3 Principle:**

![](media/principle_09_vision.svg)

Lesson 9 does not use a bare camera but a vision module with its own processing: camera, processor and screen on one board. Recognition happens inside the module; the controller only sends commands and reads results.

##### **9.3.1 Division of labour**

The controller does three things: pick a mode, send the command, parse the returned string. Image capture and recognition run on the module — the ESP32-S3 already handles the matrix, motors and servos, and adding image processing on top would drop it to single-digit frame rates.

The module has four algorithms, one command each: `color` returns `COLOR:RED`; `line` returns `LINE:offset,angle,valid`; `face` returns `FACE:x,y`; `qr` returns `QR:content`. Every reply is a fixed-format string that the controller splits on the colon. Colour mode is the most direct: pixels are classified by colour and the dominant one in the region is returned.

When debugging in Thonny, the Shell prints the returned string, so you can see what the module is saying before writing the control logic.

#### **9.4 Experiment 1: AI Vision Module: Color Tracking and Grabbing**

- **Mounting A:** the lens points down at the ground. Refit the module as shown in Section 9.9 before this experiment.

![](media/intro_17.jpg)

From this lesson on, the car can see colors. The small camera on the pan-tilt does not send the picture back for the controller to process — it is a small computer in its own right, doing the recognition inside the module and returning a single word to the Shell: RED or YELLOW. This lesson lets the car sort blocks by color.

##### **9.4.1 Expected Behavior:**

![](media/A17.gif)

##### **9.4.2 Test Code:**

```python
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

SPEED_RUN = 180
SPEED_TURN = 180
SPEED_APPROACH = 150

CLAW_OPEN = 125
CLAW_CLOSE = 65
PAN_CENTER = 90

T_APPROACH = 350           # Approach time (ms)
T_TURN = 600               # Time to turn 90 deg in place (ms)
T_DELIVER = 800            # Delivery time (ms)

FACE_EYES = 0
FACE_SMILE = 1
FACE_HEART = 2

eyes = bytes([
    0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
    0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])

car = MiniTrackedTankRobot()
car.Motor_init()
car.Servo_init(42)
car.Claw_init(11)
car.Matrix_init(9, 8)

car.Servo_set_angle(PAN_CENTER)
car.Claw_set_angle(CLAW_OPEN)
car.stop_motor()

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.COLOR)

cur_face = -1


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    elif face == FACE_SMILE:
        car.Matrix_display(smile)
    else:
        car.Matrix_display(heart)


def pick_and_deliver(color):
    # Outbound: approach -> grab -> turn -> deliver -> release; return to the start in reverse order
    print('1 Approaching slowly')
    car.forward(SPEED_APPROACH, SPEED_APPROACH)
    time.sleep_ms(T_APPROACH)
    car.stop_motor()

    print('2 Grabbing')
    car.Claw_set_angle(CLAW_CLOSE)
    time.sleep_ms(400)
    show_face(FACE_HEART)

    print('3 Turning by color: red left, yellow right')
    if color == 'RED':
        car.left(SPEED_TURN, SPEED_TURN)
    else:
        car.right(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(T_TURN)
    car.stop_motor()

    print('4 Delivering')
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep_ms(T_DELIVER)
    car.stop_motor()

    print('5 Opening the gripper to unload')
    car.Claw_set_angle(CLAW_OPEN)
    time.sleep_ms(300)

    print('6 Reversing to the turning point')
    car.back(SPEED_RUN, SPEED_RUN)
    time.sleep_ms(T_DELIVER)
    car.stop_motor()

    print('7 Turning back straight')
    if color == 'RED':
        car.right(SPEED_TURN, SPEED_TURN)
    else:
        car.left(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(T_TURN)
    car.stop_motor()

    print('8 Reversing to the start')
    car.back(SPEED_APPROACH, SPEED_APPROACH)
    time.sleep_ms(T_APPROACH)
    car.stop_motor()

    show_face(FACE_SMILE)
    print('Delivery finished, back at the start')


show_face(FACE_EYES)
print('Color tracking car ready, place a red or yellow block in front of the car')
time.sleep(1)

while True:
    cam.read()
    color = cam.color()

    # No target, or not red or yellow: stop and wait
    if color not in ('RED', 'YELLOW'):
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    print('Target detected: ', color)
    show_face(FACE_SMILE)
    cam.clearColor()

    pick_and_deliver(color)

    cam.flush()                 # Discard the data buffered during the manoeuvre
    cam.clearColor()
    show_face(FACE_EYES)
    time.sleep(2)               # Cool down for 2 seconds before looking for the next target
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `aicam.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **9.4.3 Flowchart:**

Once a color is recognized the eight steps run in sequence, five on the way out and three on the way back:

![](media/color_pick_flow.png)

##### **9.4.4 Code Explanation:**

**(1) Three durations decide how far and how far around**

```python
SPEED_RUN = 180
SPEED_TURN = 180
SPEED_APPROACH = 150

CLAW_OPEN = 125
CLAW_CLOSE = 65
PAN_CENTER = 90

T_APPROACH = 350           # Approach time (ms)
T_TURN = 600               # Time to turn 90 deg in place (ms)
T_DELIVER = 800            # Delivery time (ms)
```

None of the actions confirms with a sensor whether it has arrived; everything runs for a set time, and the `T_` constants are those times (`T_TURN` corresponds to a 90-degree pivot). Calibrate them on the actual floor: the same 600 ms turns 90 degrees with a full battery and maybe 70 degrees when it is low.

**(2) Red left, yellow right — five steps out, three back**

```python
def pick_and_deliver(color):
    # Outbound: approach -> grab -> turn -> deliver -> release; return to the start in reverse order
    print('1 Approaching slowly')
    car.forward(SPEED_APPROACH, SPEED_APPROACH)
    time.sleep_ms(T_APPROACH)
    car.stop_motor()

    print('2 Grabbing')
    car.Claw_set_angle(CLAW_CLOSE)
    time.sleep_ms(400)
    show_face(FACE_HEART)

    print('3 Turning by color: red left, yellow right')
    if color == 'RED':
        car.left(SPEED_TURN, SPEED_TURN)
    else:
        car.right(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(T_TURN)
    car.stop_motor()

    print('4 Delivering')
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep_ms(T_DELIVER)
    car.stop_motor()

    print('5 Opening the gripper to unload')
    car.Claw_set_angle(CLAW_OPEN)
    time.sleep_ms(300)

    print('6 Reversing to the turning point')
    car.back(SPEED_RUN, SPEED_RUN)
    time.sleep_ms(T_DELIVER)
    car.stop_motor()

    print('7 Turning back straight')
    if color == 'RED':
        car.right(SPEED_TURN, SPEED_TURN)
    else:
        car.left(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(T_TURN)
    car.stop_motor()

    print('8 Reversing to the start')
    car.back(SPEED_APPROACH, SPEED_APPROACH)
    time.sleep_ms(T_APPROACH)
    car.stop_motor()

    show_face(FACE_SMILE)
    print('Delivery finished, back at the start')
```

Outbound: approach slowly, close the claw, turn left or right by color, drive to the drop zone, open the jaws. The return reverses those steps so the car can start looking for the next block from the start point. Change the color rule in **both** the third and seventh steps or the return turn will not undo the outbound one. Each step is timed with `sleep_ms(T_*)`; the 400 ms after closing the claw is reserved for the servo to actually move, otherwise the car turns before the ball is gripped.

**(3) Recognize, clear, and cool down**

```python
while True:
    cam.read()
    color = cam.color()

    # No target, or not red or yellow: stop and wait
    if color not in ('RED', 'YELLOW'):
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    print('Target detected: ', color)
    show_face(FACE_SMILE)
    cam.clearColor()

    pick_and_deliver(color)

    cam.flush()                 # Discard the data buffered during the manoeuvre
    cam.clearColor()
    show_face(FACE_EYES)
    time.sleep(2)               # Cool down for 2 seconds before looking for the next target
```

Each pass calls `cam.read()` for the new frame and `cam.color()` for the result, accepting only red and yellow. `clearColor()` before the action is essential: the module keeps the previous result, so without clearing it the car repeats the same task after the ball is gone. During the two or three seconds of motion the module keeps sending frames, so `cam.flush()` discards the backlog — otherwise the first reading after the action is stale. A second `clearColor()` and a 2 s cool-down give the operator time to remove or replace the block.

#### **9.5 Experiment 2: AI Vision Module: Camera Line Tracking**

- **Mounting A:** the lens points down at the ground, same as Experiment 1.

![](media/intro_18.jpg)

Lesson 4 followed the line with five infrared probes mounted close to the ground; here the eyes are lifted — a camera aimed at the ground sees the line a dozen centimetres ahead, further than probes mounted down low, so the car can start steering earlier. This lesson keeps the line steady by working from the offset the camera reports.

##### **9.5.1 Expected Behavior:**

![](media/A18.gif)

Tune in this order:

1. **Tune KP first.** The code starts at `KP = 0.4`; set KD to 0 and adjust KP from there until the car follows the line but weaves through the curves.
2. **Then add KD.** The code starts at `KD = 0.6`; adjust from there and watch whether the weaving settles. Too much KD and the car shakes — every correction is too violent, like a twitch.
3. **Tune the speed last.** Raise `BASE_SPEED` from 130 to 150; if the car runs wide in the curves, the speed exceeds what the field of view can cover, so bring it back.

Camera line following is far more sensitive to light than infrared. Reflections off the floor and the edges of shadows can all be taken for the line. Test under even incandescent light or daylight, and do not run it next to a window with strong reflections.

##### **9.5.2 Test Code:**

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

##### **9.5.3 Flowchart:**

Having a line and having lost it are two completely different paths, and **the valid flag** decides which one is taken:

![](media/camera_line_flow.png)

##### **9.5.4 Code Explanation:**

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

Losing the line does not stop the car immediately: `last_error` remembers which side it was on and the wheels counter-rotate to search that way for up to 600 ms. Inside `SEARCH_DEAD` (+/-15) the direction is too uncertain and blind turning makes it worse, so the car stops. After 600 ms it stops for good and shows the sad face — shorter than Lesson 4's 1500 ms because the camera sees the line from centimeters away and the car is already past the end by then.

**(4) 5 ms is the control period**

```python
    time.sleep_ms(5)
```

`sleep_ms(5)` sets a 200 Hz loop; too long and the car cannot follow a curve, too short and CPU is wasted. `KP` and `KD` were tuned for this period, so changing it means retuning them.

#### **9.6 Experiment 3: AI Vision Module: Face Following**

- **Mounting B:** the lens faces forward. Refit the module as shown in Section 9.9 before this experiment.

![](media/intro_19.jpg)

Stand in front of the car and it turns to look at you; walk to the left and it turns left; step away and it follows. Lesson 5 followed with ultrasound, which only knew the distance; with a camera we also know which side of the picture you are on. This lesson turns the face coordinate into the speed difference between the two wheels.

##### **9.6.1 Expected Behavior:**

-  **Note:** The tests for this project used an AI face image; when you test it yourself, a photo of your own face will be recognized too.

![](media/A19.gif)

##### **9.6.2 Test Code:**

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

##### **9.6.3 Flowchart:**

Calibrate 20 frames first after power-on, and only start following when calibration is done:

![](media/face_follow_flow.png)

##### **9.6.4 Code Explanation:**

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

20 ms per iteration is 50 Hz, close to the face detector's frame rate; faster rereads the same frame, slower cannot follow a walking person. The skeleton matches Experiment 2, but a lost line is searched for because a line does not move, whereas a lost person is stopped: chasing someone who walked away is unsafe.

#### **9.7 Experiment 4: AI Vision Module: QR Code Task Cards**

- **Mounting B:** the lens faces forward, same as Experiment 3.

![](media/intro_20.jpg)

Hold a card with a QR code in front of the car, wave it once, and the car takes a look and drives forward for a second; swap the card and it traces an arc to the left. Four cards each hide one command — FORWARD, BACKWARD, LEFT, RIGHT. This lesson teaches the car to remember the card it just read and accept the next one only after the card has been taken away.

##### **9.7.1 Expected Behavior:**

This lesson needs four task cards: print the four below and cut them out (leave a white margin all round, do not cut into the code), or simply display them on a phone or computer screen for the car to scan.

:::{admonition} Tip
:class: tip
Search for "QR code generator" online and you will find plenty of free tools. Use whichever you like to generate the QR images you need (keep each code within about 10 characters).
:::

| FORWARD | BACKWARD |
| --- | --- |
| ![](media/qr_forward.png) | ![](media/qr_backward.png) |
| LEFT | RIGHT |
| ![](media/qr_left.png) | ![](media/qr_right.png) |

After power-on the pan-tilt turns to 90° first, the matrix shows the eyes and the Shell prints `QR task cards ready`.

| Card | Bytes | Action |
| --- | :---: | --- |
| `FORWARD` | 7 | Both wheels forward at the same speed for 1 s |
| `BACKWARD` | 8 | Both wheels reversed at the same speed for 1 s |
| `LEFT` | 4 | Left slow, right fast, arc to the left for 1 s |
| `RIGHT` | 5 | Left fast, right slow, arc to the right for 1 s |

![](media/A20-1.gif)

![](media/A20-2.gif)

##### **9.7.2 Test Code:**

```python
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

PAN_CENTER = 90

SPEED_MOVE = 150           # Forward / backward speed
SPEED_TURN_OUT = 150       # Outer wheel speed for arc turns
SPEED_TURN_IN = 50         # Inner wheel speed for arc turns
ACTION_TIME = 1000         # Duration of each card action (ms)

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
time.sleep_ms(300)

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.QR)

cur_face = -1
last_qr = ''


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


def do_task(qr):
    show_face(FACE_SMILE)

    key = qr.strip().upper()

    if key == 'FORWARD':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Drive straight for a while
    elif key == 'BACKWARD':
        car.back(SPEED_MOVE, SPEED_MOVE)                       # Reverse for a while
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Slow left and fast right: arc to the left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Fast left and slow right: arc to the right
    else:
        return                                                 # Not one of these four cards: do nothing

    time.sleep_ms(ACTION_TIME)
    car.stop_motor()


show_face(FACE_EYES)
print('QR task cards ready')
time.sleep(1)              # Wait for the module to finish switching mode

while True:
    cam.read()
    qr = cam.qr()

    # No card in view: clear last_qr to unlock
    if qr == '':
        last_qr = ''
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    # The same card is still held: skip so the action is not repeated
    if qr == last_qr:
        time.sleep_ms(20)
        continue

    # New card: record it before acting so it is not triggered again during the action
    last_qr = qr
    print('QR code scanned: ', qr, ' bytes ', len(qr))
    do_task(qr)

    time.sleep_ms(20)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `aicam.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **9.7.3 Flowchart:**

Each round does three things only: read the card, decide whether it is a new card, execute:

![](media/qr_task_flow.png)

##### **9.7.4 Code Explanation:**

**(1) No card unlocks; the same card is skipped**

```python
while True:
    cam.read()
    qr = cam.qr()

    # No card in view: clear last_qr to unlock
    if qr == '':
        last_qr = ''
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    # The same card is still held: skip so the action is not repeated
    if qr == last_qr:
        time.sleep_ms(20)
        continue
```

The camera scans more than ten times a second, so one card is read repeatedly; `last_qr` remembers the last executed content and identical content is skipped. **Clearing it when the card is removed is mandatory** — bring the same card back and it would otherwise never trigger again. The `sleep_ms(20)` before each `continue` is essential: without it `while True` spins tens of thousands of times a second, eating CPU and starving the vision module's serial data.

**(2) Record first, then execute**

```python
    # New card: record it before acting so it is not triggered again during the action
    last_qr = qr
    print('QR code scanned: ', qr, ' bytes ', len(qr))
    do_task(qr)

    time.sleep_ms(20)
```

Reverse the order and the action repeats: `do_task()` blocks for `ACTION_TIME` (1 s) while the serial port keeps receiving, filling the buffer with the same card. If `last_qr` is written only after it returns, the next pass still sees a new card and fires again. Recording first is like locking the door on the way in.

**(3) Clean before comparing; unknown cards do nothing**

```python
def do_task(qr):
    show_face(FACE_SMILE)

    key = qr.strip().upper()

    if key == 'FORWARD':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Drive straight for a while
    elif key == 'BACKWARD':
        car.back(SPEED_MOVE, SPEED_MOVE)                       # Reverse for a while
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Slow left and fast right: arc to the left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Fast left and slow right: arc to the right
    else:
        return                                                 # Not one of these four cards: do nothing
```

Cards store uppercase English such as `FORWARD`, but generation tools and pasting can add whitespace or newlines; `strip()` removes them and `upper()` normalizes case. The code works on a copy `key` and leaves `qr` untouched, so `last_qr` keeps exactly what the module returned — useful for finding a stray trailing space. Cards must use English: the module outputs ASCII, and Chinese becomes multi-byte, making `strip()`, `upper()` and `==` unreliable. Unknown cards return immediately, before the timed delay and `stop_motor()`, so an unrecognized card cannot drive for a full second as if it were a real command.

**(4) Arc steering and byte counts**

```python
    if key == 'FORWARD':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Drive straight for a while
    elif key == 'BACKWARD':
        car.back(SPEED_MOVE, SPEED_MOVE)                       # Reverse for a while
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Slow left and fast right: arc to the left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Fast left and slow right: arc to the right
```

Inner 50 and outer 150 are **both positive and only different**, producing an arc rather than a pivot; pivoting on a narrow field tends to knock the ball away. Set `SPEED_TURN_IN` negative if you want a true spin. The printed `len(qr)` distinguishes 'correct content with a stray newline' from 'wrong content' — a hidden `\r` is hard to spot in printed text. Python's `len()` counts characters, which equal bytes for the four English cards (7 / 8 / 4 / 5); use `len(qr.encode())` for a Chinese card. Every card runs for `ACTION_TIME` and then stops, so one command cannot drive forever.

#### **9.8 Parameters:**

| Item | Parameter |
| --- | --- |
| Module | TinyVision AI camera |
| Link | hardware serial 2, 9600 8N1 |
| Controller RX / TX | IO18 / IO17 |
| Modes | `color` / `line` / `face` / `qr` |
| Replies | `COLOR:name` / `LINE:offset,angle,valid` / `FACE:x,y` / `QR:content` |
| Card payload | `FORWARD` / `BACKWARD` / `LEFT` / `RIGHT` |
| Pan angle | 90° (fixed during follow) |

#### **9.9 Wiring:**

The modules in the last four lessons all sit on the pan-tilt and turn with the servo; only the lens direction changes. Experiments 1 and 2 use mounting A with the lens facing the floor; experiments 3 and 4 use mounting B with the lens facing forward. Re-mount the module following the assembly chapter when you switch, and the UART cable stays on the right-hand header of the expansion board — it does not need rewiring when the orientation changes.

| Vision module | Controller | Note |
| --- | :---: | --- |
| TX | IO18 | module sends, controller receives |
| RX | IO17 | controller sends, module receives |
| VCC | 5V | module power |
| GND | GND | common ground required |

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| Dot matrix CLK / DIN | IO9 / IO8 |
| Pan-tilt servo | IO42 |
| Gripper servo | IO11 |


#### **9.10 Troubleshooting:**

##### **9.10.1 Experiment: AI Vision Module: Color Tracking and Grabbing**

(1) If the Shell below Thonny never shows a recognition result, or `AiCam` raises an error on initialization and no data arrives, do not start editing the code — check first that the vision module's TX goes to IO18 and its RX to IO17, that the two wires are crossed, and that the baud rate is 9600. A module that never replies and reports `OSError: [Errno 19] ENODEV` is usually a loose or reversed wire; an `OSError` saying the pin is in use means IO18/IO17 are used elsewhere, so remove that and **Run/Save to the board** again.

(2) If the Shell keeps printing **Target detected** but the car does not move, check whether `T_APPROACH` has been set to 0 — with no duration the approach never runs; then check the battery, since the motors cannot move at low voltage, and try a fully charged pack.

(3) Missing the block is the old weakness of the fixed `T_APPROACH = 350` step: on carpet the friction is higher and 350 ms is not enough, so try 500 ms. It is essentially estimating distance by time; closing the loop with the ultrasonic sensor would be steadier.

(4) Recognizing the wrong color means the module is sensitive to lighting, and yellow is easily taken for red under warm lamps. Test under white light or daylight, and do not run it next to strongly tinted lighting.

##### **9.10.2 Experiment: AI Vision Module: Camera Line Tracking**

(1) An `ImportError` as soon as it starts, saying `aicam` or `mini_tracked_tank_robot` cannot be found, means the library files are not in the board's `lib/`. Use Thonny to save `aicam.py` and `mini_tracked_tank_robot.py` into the `lib/` directory on the board's file system, then run it again.

(2) If `AiCam` hangs on initialization and no picture data arrives in the Shell, check the wiring first: the vision module's TX to IO18 and RX to IO17, the two wires crossed, at 9600 baud. A module that does not respond at all shows up as `OSError: [Errno 19] ENODEV`, which is almost always a loose or reversed wire — sort that out and **Run/Save to the board** again.

(3) If the car weaves and swings left and right through the curves, tune `KP` and `KD`. The current values are `KP = 0.4` and `KD = 0.6`: hold KD and lower KP until the car follows the line, then add KD to settle the weaving; too much KD makes the car shiver like a twitch, so back off a little.

(4) If it keeps losing the line and cannot find it again, look at `SEARCH_DEAD = 15`, `SEARCH_SPEED = 90` and `LOST_TIMEOUT = 600`: too small a dead zone and the car searches back and forth, too short a timeout and it simply stops. Reflections off the floor and shadow edges are also often taken for the line, so test under even white light.

##### **9.10.3 Experiment: AI Vision Module: Face Following**

(1) If no face coordinates can be read in the Shell and `AiCam` does not respond when initialized, check the vision module wiring first: TX to IO18, RX to IO17, crossed, at 9600 baud. A module that does not respond at all shows up as `OSError: [Errno 19] ENODEV` — check that the wire is not loose or reversed, then **Run/Save to the board** again.

(2) If the car follows too eagerly and sways left and right, lower `KP = 0.5` to 0.3, or raise `DEAD_ZONE = 8` to 15 — a slightly bigger dead zone stops the shivering. If instead it only moves sluggishly after the person has gone, raise KP to 0.8 or `FOLLOW_SPEED = 100` to 130.

(3) Do not skip the calibration step. Stand still in front of the lens and only walk around after the Shell prints **Frame center locked**; if you sway while calibrating the center value is off and the car will keep looking at you sideways afterwards.

(4) If the car keeps charging forward after the person leaves the picture, note that `LOST_STOP = 300` is the number of milliseconds before it stops after losing the face — lower it if the stop feels too slow.

##### **9.10.4 Experiment: AI Vision Module: QR Code Task Cards**

(1) If `AiCam` prints nothing when initialized and the Shell cannot read QR codes, check the vision module wiring first: TX to IO18, RX to IO17, crossed, at 9600 baud. With no response at all, look up `OSError: [Errno 19] ENODEV`, reseat the wires and then **Run/Save to the board**.

(2) If the card is held still and the car only moves once and then stops, that is normal — the code deduplicates and the same card does not retrigger. To make it move again, take the card away so the view is empty for a moment, then hold it back up.

(3) If the card cannot be scanned, check distance and lighting first: closer than 5 cm it cannot focus, farther than 30 cm the code is too small, and 10 to 25 cm is the most reliable range; backlighting or shadow washes out the black-and-white contrast, so let the light fall on the card from behind you.

(4) The content must be plain English with no spaces. Confirm by scanning your own printed card with a phone; a trailing space can be removed with `.strip()` and lowercase can be converted with `.upper()`, but something printed as `Forward!` with a symbol cannot be salvaged and the card has to be remade.
