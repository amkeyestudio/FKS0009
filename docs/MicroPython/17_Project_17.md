### Project 17: AI Vision Module: Color Tracking and Grabbing

#### **1. Introduction:**

![](media/intro_17.jpg)

From this lesson on, the car can see colors. The small camera on the pan-tilt does not send the picture back for the controller to process — it is a small computer in its own right, doing the recognition inside the module and returning a single word to the Shell: RED or YELLOW. This lesson lets the car sort blocks by color.


#### **2. Parts List:**
Components used in this lesson:

| TinyVision AI vision camera ×1 | 9G servo (180°) ×2 | Large mechanical gripper (partly assembled) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_13.png) | ![](../media/kit_08.png) |
| 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The red and yellow building blocks used in this course need to be prepared by yourself!**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Module | TinyVision AI camera |
| Communication | Hardware serial port 2, 9600 8N1 |
| Controller RX / TX | IO18 / IO17 |
| Recognition mode | `color` |
| Return format | `COLOR:RED` / `COLOR:YELLOW` / `COLOR:NONE` |
| Approach speed | 150 |
| Turning / delivery speed | 180 |
| Approach duration | 350 ms |
| Turning duration | 600 ms |
| Delivery duration | 800 ms |

#### **4. Wiring:**

Lessons 19 and 20 use mounting method B with the lens facing horizontally forward, while Lessons 17 and 18 use mounting method A with the lens facing the ground. Remount the module as described in Chapter 2 when switching lessons, and the UART wires stay on the pin header on the right side of the expansion board, so they do not need reconnecting when the orientation changes.



| Vision module | Controller | Description |
| --- | :---: | --- |
| TX | IO18 | Module sends, controller receives |
| RX | IO17 | Controller sends, module receives |
| VCC | 5V | Module power supply |
| GND | GND | Common ground required |

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| Matrix CLK / DIN | IO9 / IO8 |
| Pan servo | IO42 |
| Gripper servo | IO11 |

**Mounting method A:**

![](media/A-1.png)

![](media/A-2.png)

![](media/A-3.png)

![](media/A-4.png)

![](media/IMG_9076.jpg)

![](media/A-6.png)

TX must cross-connect to RX: a serial link has one side sending and the other receiving, so the transmitting pin (TX) of one end goes to the receiving pin (RX) of the other. Wiring TX-TX puts two transmitters against each other, and RX-RX leaves two inputs floating; neither side receives data and every `setMode()` call is silently lost. Calling `cam.setMode(cam.COLOR)` with no reaction from the module at all is the sign of this mistake.

#### **5. Flowchart:**

Once a color is recognized the eight steps run in sequence, five on the way out and three on the way back:

![](media/color_pick_flow.png)

#### **6. Test Code:**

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
#### **7. Code Explanation:**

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

#### **8. Expected Behavior:**

![](media/A17.gif)

#### **9. Troubleshooting:**

(1) If the Shell below Thonny never shows a recognition result, or `AiCam` raises an error on initialization and no data arrives, do not start editing the code — check first that the vision module's TX goes to IO18 and its RX to IO17, that the two wires are crossed, and that the baud rate is 9600. A module that never replies and reports `OSError: [Errno 19] ENODEV` is usually a loose or reversed wire; an `OSError` saying the pin is in use means IO18/IO17 are used elsewhere, so remove that and **Run/Save to the board** again.

(2) If the Shell keeps printing **Target detected** but the car does not move, check whether `T_APPROACH` has been set to 0 — with no duration the approach never runs; then check the battery, since the motors cannot move at low voltage, and try a fully charged pack.

(3) Missing the block is the old weakness of the fixed `T_APPROACH = 350` step: on carpet the friction is higher and 350 ms is not enough, so try 500 ms. It is essentially estimating distance by time; closing the loop with the ultrasonic sensor would be steadier.

(4) Recognizing the wrong color means the module is sensitive to lighting, and yellow is easily taken for red under warm lamps. Test under white light or daylight, and do not run it next to strongly tinted lighting.
