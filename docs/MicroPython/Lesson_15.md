### Lesson 15: TinyVision AI vision camera - Traffic Card Car

![](media/lesson_intro_09_6.jpg)

Hold a traffic card in front of the car and one glance tells it where to go: the straight card drives forward, the left card arcs left, the right card arcs right, and the U-turn card spins half a circle. Four cards, four actions — more intuitive than QR task cards because the arrows are printed right on them, so there is no code to memorize. As in Lesson 13, holding a card triggers only once; take it away and hold it up again to trigger another action. This lesson uses Mounting B with the lens facing forward.

#### **15.1 Expected Behavior:**

- **Mounting B:** the lens faces forward, same as Lesson 12. At power-on the pan-tilt levels itself to 90 degrees and stays there.

The four traffic cards used in this lesson **need to be printed by yourself**: print the four images below and cut them out (leave a white margin all round), then hold a card about 10-25 cm in front of the car to trigger it:

| ![](media/card_straight.png) | ![](media/card_left.png) |
| :---: | :---: |
| ![](media/card_right.png) | ![](media/card_uturn.png) |

| Card | Reply string | Action | Duration |
| --- | --- | --- | :---: |
| Straight | `STRAIGHT` | Both wheels forward at the same speed | 1000 ms |
| Left | `LEFT` | Left 50 / right 150, arc left | 1000 ms |
| Right | `RIGHT` | Left 150 / right 50, arc right | 1000 ms |
| U-turn | `UTURN` | Spin left about 180 degrees in place | 1500 ms |

A smiley appears on the dot matrix while a card is held, returning to the two eyes when it is removed. Targets other than these four cards do not drive the car. The 1500 ms U-turn duration is a reference value — floor friction differs from one surface to another, so tune `UTURN_TIME` if the turn falls short or overshoots.

![](media/P15.gif)

#### **15.2 Test Code:**

```python
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

PAN_CENTER = 90            # Mounting B: level the pan-tilt straight ahead, camera forward

SPEED_MOVE = 150           # Forward speed
SPEED_TURN_OUT = 150       # Outer wheel speed when turning
SPEED_TURN_IN = 50         # Inner wheel speed when turning
SPEED_SPIN = 150           # Speed for turning around in place
ACTION_TIME = 1000         # Forward / turn duration (ms)
UTURN_TIME = 1500          # Turn-around duration (ms), fine-tune for your car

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

car.Servo_set_angle(PAN_CENTER)   # Level the lens straight ahead at startup (Mounting B)
car.stop_motor()
time.sleep_ms(300)

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.CARD)              # Card recognition mode

cur_face = -1
last_card = ''


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


def do_task(card):
    show_face(FACE_SMILE)

    key = card.strip().upper()     # Trim and uppercase before comparing

    if key == 'STRAIGHT':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Forward
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Left slow, right fast, arc left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Left fast, right slow, arc right
    elif key == 'UTURN':
        car.drive(-SPEED_SPIN, SPEED_SPIN)                     # Spin left in place to turn around
    else:
        return                                                 # Not one of the four cards, do nothing

    time.sleep_ms(UTURN_TIME if key == 'UTURN' else ACTION_TIME)
    car.stop_motor()                                           # Stop when time is up


show_face(FACE_EYES)
print('Traffic card car ready')
time.sleep(1)              # Wait for the mode switch to finish

while True:
    cam.read()
    card = cam.card()

    # No card in view: clear last_card to unlock
    if card == '':
        last_card = ''
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    # Same card still held: skip, do not repeat
    if card == last_card:
        time.sleep_ms(20)
        continue

    # New card: record first, then act, to avoid repeat triggers
    last_card = card
    print('Card recognized: ', card)
    do_task(card)
    cam.flush()            # Discard old frames buffered during the action

    time.sleep_ms(20)
```

:::{admonition} Note
:class: note
**This lesson needs three files**: `01_Card_Tasks.py` (main program), `aicam.py` (vision module driver library) and `mini_tracked_tank_robot.py` (board driver library). Put both libraries where the car can import them; `setMode()` and all the mode readers live in `aicam.py`.
:::

#### **15.3 Flowchart:**

Each round does three things: read the card, decide whether it is new, and dispatch the matching action:

![](media/card_task_flow.png)

#### **15.4 Code Explanation:**

**(1) Level the lens first (Mounting B)**

```python
car = MiniTrackedTankRobot()
car.Motor_init()
car.Servo_init(42)
car.Matrix_init(9, 8)

car.Servo_set_angle(PAN_CENTER)   # Level the lens straight ahead at startup (Mounting B)
car.stop_motor()
time.sleep_ms(300)
```

In Mounting B the module sits on the pan-tilt and the lens must face forward to see a card held in front of the car. `Servo_init(42)` attaches the pan-tilt servo to IO42, `Servo_set_angle(90)` levels the lens straight ahead, and `sleep_ms(300)` waits for the servo to arrive — without the delay the module starts recognizing at an angle other than 90 degrees and a card held dead ahead may be missed. The UART wiring is identical for Mountings A and B, so changing orientation needs no rewiring.

**(2) No card unlocks, same card is skipped**

```python
    # No card in view: clear last_card to unlock
    if card == '':
        last_card = ''
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    # Same card still held: skip, do not repeat
    if card == last_card:
        time.sleep_ms(20)
        continue
```

The camera scans more than ten times a second, so the same card is read repeatedly. `last_card` remembers which card was executed and skips identical content, so one action runs only once. **When the card is taken away, `last_card` must be cleared** — otherwise putting it back yields the same string and never triggers. This differs from the QR cards in Lesson 13: there `last_qr` is not cleared on a blank frame, so taking a card away and showing it again does not retrigger; here `last_card` is cleared, so removing and showing a card again triggers it once more. In the library's `aicam.py`, the CARD branch clears no-card frames (`NONE` or an empty string) to empty, so an empty string from `cam.card()` means no card is in view.

**(3) Record first, then act**

```python
    # New card: record first, then act, to avoid repeat triggers
    last_card = card
    print('Card recognized: ', card)
    do_task(card)
    cam.flush()            # Discard old frames buffered during the action

    time.sleep_ms(20)
```

Reversing the order causes repeat triggers: the longest `sleep_ms(1500)` inside `do_task()` blocks the main loop, but the serial port keeps receiving and buffers the same card; when the action finishes and that old data is read, `last_card` has not been set yet and the same card is treated as new. Recording `last_card` before acting is like locking the door on the way in. After the action, `cam.flush()` discards the old frames buffered meanwhile so the next round cannot read a stale card.

**(4) Four cards dispatch different actions and durations**

```python
    if key == 'STRAIGHT':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Forward
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Left slow, right fast, arc left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Left fast, right slow, arc right
    elif key == 'UTURN':
        car.drive(-SPEED_SPIN, SPEED_SPIN)                     # Spin left in place to turn around
    else:
        return                                                 # Not one of the four cards, do nothing

    time.sleep_ms(UTURN_TIME if key == 'UTURN' else ACTION_TIME)
    car.stop_motor()                                           # Stop when time is up
```

The card name is passed through `strip()` and `upper()` before comparison, tolerating a trailing newline or lowercase replies from the module. `car.forward()` drives both wheels forward at the same speed; `car.drive(left, right)` sets each wheel separately: left and right turn keep both wheels forward at different speeds, tracing an arc rather than spinning in place, while the U-turn reverses the left wheel and drives the right one forward to rotate about 180 degrees. The U-turn uses its own `UTURN_TIME` (1500 ms) while the other three use `ACTION_TIME` (1000 ms), because a half turn takes longer than a straight run. `stop_motor()` runs at the end of every known card so a single command cannot drive the car forever. A card outside these four returns immediately, without even running `sleep_ms()`.

**(5) Differential drive, sign sets direction**

```python
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Left slow, right fast, arc left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Left fast, right slow, arc right
    elif key == 'UTURN':
        car.drive(-SPEED_SPIN, SPEED_SPIN)                     # Spin left in place to turn around
```

The speeds passed to `car.drive(left, right)` are signed: positive means forward, negative reverse, and zero stops. Forward gives both wheels the same sign and value, an arc gives the same sign but different values, and a U-turn gives opposite signs. Speed ranges from 0 to 255 and is clamped above that, so `SPEED_MOVE` and `SPEED_SPIN` sit at 150 — enough for a reliable start without running too fast. `car.forward()` and `car.stop_motor()` are wrappers around `drive()` that pass two wheel speeds.

#### **15.5 Troubleshooting:**

##### **15.5.1 Lesson: Traffic Card Car**

(1) **Holding a card triggers only once**: this is normal — deduplication is working. To trigger again, take the card away to clear the frame, then hold it up again.

(2) **Card not recognized**: too close (under 5 cm) the camera cannot focus, too far (over 30 cm) the card is too small — 10-25 cm works best. Keep the card face square to the lens, not tilted; backlighting or shadows also confuse the module, so let the light source shine from behind you onto the card.

(3) **U-turn falls short or overshoots**: the default `UTURN_TIME` of 1500 ms is a reference; floor friction and battery level both affect the actual angle. Increase it if the turn is short, decrease it if the car spins too far, and tune against your own car.

(4) **Lens cannot see the card**: first confirm the pan-tilt is level at 90 degrees — at power-on the code calls `car.Servo_set_angle(90)`; if the module is crooked, check the pan-tilt servo wiring (IO42). UART TX and RX must be crossed (module TX to development board IO18, module RX to development board IO17); wired TX-to-TX neither side receives, and the tell-tale sign is the serial monitor showing `MODE:CARD` with no response.

(5) **ImportError at runtime**: make sure `aicam.py` and `mini_tracked_tank_robot.py` are in a directory the car can import from; the script will not run if either library is missing.
