### AI Vision Module Experiment 4: QR Code Task Cards

- **Mounting B:** the lens faces forward, same as Experiment 3.

![](media/intro_20.jpg)

Hold a card with a QR code in front of the car, wave it once, and the car takes a look and drives forward for a second; swap the card and it traces an arc to the left. Four cards each hide one command — FORWARD, BACKWARD, LEFT, RIGHT. This lesson teaches the car to remember the card it just read and accept the next one only after the card has been taken away.

##### **4.1 Expected Behavior:**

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

##### **4.2 Test Code:**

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

##### **4.3 Flowchart:**

Each round does three things only: read the card, decide whether it is a new card, execute:

![](media/qr_task_flow.png)

##### **4.4 Code Explanation:**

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

The camera scans more than ten times a second, so one card is read repeatedly; `last_qr` remembers the last executed content and identical content is skipped. **Clearing it when the card is removed is mandatory** — bring the same card back and it would otherwise never trigger again. The `sleep_ms(20)` before each `continue` is essential: without it `while True` spins tens of thousands of times a second, eating CPU and starving the TinyVision AI vision camera's serial data.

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

Cards store uppercase English such as `FORWARD`, but generation tools and pasting can add whitespace or newlines; `strip()` removes them and `upper()` normalizes case. The code works on a copy `key` and leaves `qr` untouched, so `last_qr` keeps exactly what the module returned — useful for finding a stray trailing space. Cards must use uppercase English for stable comparison. Unknown cards return immediately, before the timed delay and `stop_motor()`, so an unrecognized card cannot drive for a full second as if it were a real command.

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

Inner 50 and outer 150 are **both positive and only different**, producing an arc rather than a pivot; pivoting on a narrow field tends to knock the ball away. Set `SPEED_TURN_IN` negative if you want a true spin. The printed `len(qr)` distinguishes 'correct content with a stray newline' from 'wrong content' — a hidden `\r` is hard to spot in printed text. Python's `len()` counts characters, which equal bytes for the four English cards (7 / 8 / 4 / 5). Every card runs for `ACTION_TIME` and then stops, so one command cannot drive forever.

#### **4.5 Troubleshooting:**

##### **4.5.1 Experiment: QR Code Task Cards**

(1) If `AiCam` prints nothing when initialized and the Shell cannot read QR codes, check the TinyVision AI vision camera wiring first: TX to IO18, RX to IO17, crossed, at 9600 baud. With no response at all, look up `OSError: [Errno 19] ENODEV`, reseat the wires and then **Run/Save to the board**.

(2) If the card is held still and the car only moves once and then stops, that is normal — the code deduplicates and the same card does not retrigger. To make it move again, take the card away so the view is empty for a moment, then hold it back up.

(3) If the card cannot be scanned, check distance and lighting first: closer than 5 cm it cannot focus, farther than 30 cm the code is too small, and 10 to 25 cm is the most reliable range; backlighting or shadow washes out the black-and-white contrast, so let the light fall on the card from behind you.

(4) The content must be plain English with no spaces. Confirm by scanning your own printed card with a phone; a trailing space can be removed with `.strip()` and lowercase can be converted with `.upper()`, but something printed as `Forward!` with a symbol cannot be salvaged and the card has to be remade.
