### Project 5: Ultrasonic Following

#### **1. Introduction:**

![](media/intro_05.jpg)

The car from Lesson 4 goes around obstacles; this lesson does the opposite and makes it actively follow a person. Hold a hand 30 to 50 cm in front and it follows; 10 to 30 cm it waits; under 10 cm it backs away; take the hand away and it stops with a question mark on the dot matrix.


#### **2. Parts List:**
Components used in this lesson:

| Ultrasonic module ×1 | 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_06.png) | ![](../media/kit_04.png) |
| Mini Tracked Tank Robot bottom assembly ×1 | ESP32-S3 development board ×1 |  |
| ![](../media/kit_02.png) | ![](../media/kit_03.png) |  |

**⚠️These components were already installed on the car in Chapter 2. This table is for reference only, so there is no need to remove and reinstall them; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Following band | 30–50 cm, move forward |
| Stopping band | 10–30 cm, stop and show the smiley |
| Backing-up band | closer than 10 cm, back up |
| Target lost | farther than 50 cm or invalid reading, stop and show the question mark |
| Ranging period | 100 ms |
| Forward speed | 150 for each wheel |
| Backward speed | left wheel 150, right wheel 105 (the car drifts slightly while backing up) |
| Debug output | Thonny Shell (USB REPL, 115200) |
| Dot matrix icons | heart = following, smiley = stopped, down arrow = backing up, question mark = lost |

#### **4. Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Ultrasonic | Trig | IO13 |
| Ultrasonic | Echo | IO12 |
| Dot matrix | CLK | IO9 |
| Dot matrix | DIN | IO8 |
| Left wheel motor | AIN (direction) | IO38 |
| Left wheel motor | AEN (speed) | IO21 |
| Right wheel motor | BIN (direction) | IO40 |
| Right wheel motor | BEN (speed) | IO41 |

> **Note**: the components in the wiring diagram are only there to explain the wiring relationship; when you wire it up, there is no need to take the ultrasonic module's housing apart.

![](media/PRO5.png)

#### **5. Flowchart:**

The main loop has only one decision chain, and each of the four bands corresponds to a set of actions:

![](media/follow_flow.png)

#### **6. Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Ultrasonic_init(13, 12)
car.Matrix_init(9, 8)

SAFE_DISTANCE = 30         # 30-50 cm: follow
CLOSE_DISTANCE = 10        # Closer than 10 cm: back off
MAX_DISTANCE = 50          # Farther than 50 cm: target lost

heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])
arrow_down = bytes([
    0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7E, 0xFE,
    0xFE, 0x7E, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
])
question = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x02, 0x51,
    0x59, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
])

car.stop_motor()
car.Matrix_display(smile)

while True:
    distance = car.Ultrasonic_distance()
    print('Current distance: ', distance, 'cm')

    if SAFE_DISTANCE < distance <= MAX_DISTANCE:
        # 30-50 cm: follow the target
        car.Matrix_display(heart)
        car.forward(150, 150)

    elif CLOSE_DISTANCE <= distance <= SAFE_DISTANCE:
        # 10-30 cm: good distance, hold still
        car.stop_motor()
        car.Matrix_display(smile)

    elif 0 < distance < CLOSE_DISTANCE:
        # Too close: reverse with differential speed
        car.Matrix_display(arrow_down)
        car.back(150, 105)

    else:
        # Farther than 50 cm or invalid reading: target lost
        car.stop_motor()
        car.Matrix_display(question)

    time.sleep_ms(100)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Code Explanation:**

**(1) Three thresholds define four zones**

```python
SAFE_DISTANCE = 30         # 30-50 cm: follow
CLOSE_DISTANCE = 10        # Closer than 10 cm: back off
MAX_DISTANCE = 50          # Farther than 50 cm: target lost
```

Distance is split into back up under 10 cm, stop at 10-30, follow at 30-50, and target lost above 50. Keeping them as constants makes tuning easy — raise `MAX_DISTANCE` to 60 to follow further without touching any branch.

**(2) Four branches and the zero trap**

```python
    if SAFE_DISTANCE < distance <= MAX_DISTANCE:
        # 30-50 cm: follow the target
        car.Matrix_display(heart)
        car.forward(150, 150)

    elif CLOSE_DISTANCE <= distance <= SAFE_DISTANCE:
        # 10-30 cm: good distance, hold still
        car.stop_motor()
        car.Matrix_display(smile)

    elif 0 < distance < CLOSE_DISTANCE:
        # Too close: reverse with differential speed
        car.Matrix_display(arrow_down)
        car.back(150, 105)

    else:
        # Farther than 50 cm or invalid reading: target lost
        car.stop_motor()
        car.Matrix_display(question)
```

`elif` chains short-circuit, so the order cannot change. Bounds are written out as `SAFE_DISTANCE < distance <= MAX_DISTANCE`, so 30 cm lands only in the stop zone. The third branch adds `distance > 0`: out-of-range returns 0, and without that check the car treats 'no target' as 'too close' and backs up hard; with it, 0 falls into `else`, stops and shows a question mark. Backing uses `car.back(150, 105)` with unequal wheel speeds, so the car drifts slightly instead of reversing perfectly straight.

**(3) 100 ms keeps a zone from being skipped**

```python
    time.sleep_ms(100)
```

Ten readings per second mean a target approaching at 1 m/s moves only 10 cm between readings, less than the narrowest zone, so the stop zone cannot be skipped. At 300 ms or more, a fast approach jumps straight from follow to too-close and the stop zone never engages.

#### **8. Expected Behavior:**

Four gestures made in front of the car produce four kinds of feedback:

| Hand movement | Distance reading | Car behavior | Dot matrix |
| --- | --- | --- | --- |
| Hold at 30–50 cm | 30–50 | Follow forward | Heart |
| Hold at 10–30 cm | 10–30 | Stop | Smiley |
| Move within 10 cm | Less than 10 | Back up | Down arrow |
| Take your hand away | 0 or more than 50 | Stop | Question mark |

![](media/A5.gif)

If the car rushes forward as you get closer, first check whether the two ultrasonic wires are swapped: swapping Trig and Echo keeps the reading at 0.

#### **9. Troubleshooting:**

(1) The closer your hand gets, the more the car rushes forward. First check whether the two ultrasonic wires are swapped: in the code `car.Ultrasonic_init(13, 12)` means Trig is on IO13 and Echo on IO12, and if they are swapped the reading stays at 0 and the actions become chaotic. Swap the two signal wires of the 4P connector back and check whether the **Current distance** in the Shell below Thonny is correct.

(2) When your hand waves slightly near the 30 cm boundary the car keeps twitching between driving forward and stopping, because the thresholds are too close together. Leave some margin between `SAFE_DISTANCE = 30` and `MAX_DISTANCE = 50`; do not put the two lines too close, and with a steadier reading the twitching stops.

(3) The car keeps showing the question mark and does not move. First check whether **Current distance** in the Shell is 0 or larger than `MAX_DISTANCE` (50 cm); both cases fall into the target-lost `else`. Move your hand to somewhere between 10 and 50 cm and try again, or raise `MAX_DISTANCE` to 60 if you want to follow from farther away.

(4) A Shell `ImportError` means the board-level library was not saved to the `lib/` directory on the board; `NameError: name 'SAFE_DISTANCE' isn't defined` means the names of the three threshold constants have diverged. Make `SAFE_DISTANCE = 30`, `CLOSE_DISTANCE = 10`, and `MAX_DISTANCE = 50` before the loop match the names used below.
