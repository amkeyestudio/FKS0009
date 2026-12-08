### Project 9: Gripper Control and Grabbing

#### **1. Introduction:**

![](media/intro_09.jpg)

A gripper is mounted on the front of the car: two 3D-printed jaws driven by a 9G servo, with only two postures — closed at 65° and open at 125° — and the later object grabbing and ball kicking both rely on these two angles. Open and close it a few times while it is still empty, see what opening each angle gives, then put something in and try holding it.


#### **2. Parts List:**
Components used in this lesson:

| Large mechanical gripper (semi-finished) ×1 | 9G servo (180°, with cross arm) ×1 |
| :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_13.png) |
| DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_04.png) | ![](../media/kit_03.png) |
> ⚠️ **The gripper was already fitted in Chapter 2. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Signal pin | IO11 |
| Control frequency | 50 Hz |
| Pulse width range | 500–2500 µs |
| Closed angle | 65° |
| Open angle | 125° |
| Open/close step | One degree per step, 15 ms between steps |
| Time per direction | About 0.9 s (60 degrees × 15 ms) |

#### **4. Wiring:**

| Servo wire | Color (typical) | Connects to |
| --- | --- | --- |
| Signal | Orange / yellow | IO11 |
| Power | Red | 5V |
| Ground | Brown / black | GND |

![](media/7201.jpg)

![](media/PRO9.png)

#### **5. Flowchart:**

The gripper has no branches, just a four-beat cycle: open, wait, close, wait. The waiting time decides whether the motion is easy to see.

![](media/gripper_flow.png)

#### **6. Test Code:**
> ⚠️ **Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.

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

#### **7. Code Explanation:**
**(1) Import library, set constants**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

STEP_MS = 15               # Delay for each degree of rotation, smaller is faster
CLAW_OPEN = 125
CLAW_CLOSE = 65

car = MiniTrackedTankRobot()
```

- `CLAW_OPEN = 125` and `CLAW_CLOSE = 65` promote the open and closed angles to constants, so changing the opening touches only these two lines.
- `STEP_MS` is again the delay per degree; smaller moves the jaws faster. Gripper and pan-tilt share the same library and servo type, only the angle range differs.

**(2) Hold motors and pan-tilt fixed**

```python
# This lesson only moves the gripper, but the motors and the pan-tilt still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating pan-tilt signal picks up interference from the gripper PWM
car.Motor_init()
car.stop_motor()
car.Servo_init(42)
car.Servo_set_angle(90)
```

- Mirror image of Lesson 8: the gripper is the star, motors and pan-tilt must be held steady.
- `car.Motor_init()` with `car.stop_motor()` stops the B-channel wheels spinning while floating; `car.Servo_init(42)` with `car.Servo_set_angle(90)` pins the pan-tilt at 90° so its floating signal is not disturbed by the gripper PWM.

**(3) Init gripper, close to 65°**

```python
car.Claw_init(11)
car.Claw_set_angle(CLAW_CLOSE)
time.sleep(1)
```

- `car.Claw_init(11)` sets the gripper signal pin to IO11 and `car.Claw_set_angle(CLAW_CLOSE)` closes it to 65° at power-on.
- 65° is the mechanical clamping position; never write 0°, the dead point where the gears fight each other continuously. `sleep(1)` waits one second.
- The library names these methods `Claw_*` (`Claw_init`, `Claw_set_angle`); the part itself is the gripper, and that is the name used throughout this book.

**(4) Open 65° to 125°**

```python
while True:
    for angle in range(CLAW_CLOSE, CLAW_OPEN + 1):     # 65 deg -> 125 deg: open
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

- `range(CLAW_CLOSE, CLAW_OPEN + 1)` counts 65 to 125 (hence the +1, so 125 is included), calling `car.Claw_set_angle(angle)` per degree with `sleep_ms(STEP_MS)` so the jaws open smoothly.
- Pauses 500 ms at the end of travel.

**(5) Close 125° back to 65°**

```python
    for angle in range(CLAW_OPEN, CLAW_CLOSE - 1, -1): # 125 deg -> 65 deg: close
        car.Claw_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

- The step of −1 counts 125 down to 65 (`CLAW_CLOSE - 1` so 65 is included); the two loops together make the endless open-and-close cycle.
- Lowering `CLAW_CLOSE` narrows the opening, but 65° already sits at the mechanical limit: gripping force comes from the servo's torque, and a smaller angle does not grip harder — it only keeps the servo straining.

#### **8. Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Closes to 65°, the jaws fully shut |
| 65° → 125° | Opens, in about 0.9 s |
| At 125° | Pauses 0.5 s |
| 125° → 65° | Closes, in about 0.9 s |
| Loop | Opens and closes continuously |

![](media/A9.gif)

#### **9. Troubleshooting:**

(1) The Shell reports `NameError: name 'CLAW_OPEN' isn't defined`, which means an angle constant is being used before it is defined at the top; add `CLAW_OPEN = 125` and `CLAW_CLOSE = 65` above the code that uses them.

(2) The jaws do nothing at all at power-on. First check whether the gripper servo signal wire is on IO11 — `car.Claw_init(11)` recognizes only that pin, so a wrong pin or a missing connection means the jaws will not move.

(3) Running the code reports `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library is not on the board; use Thonny's **Save to board** to put the library file into the `lib/` directory and run it again.

(4) The opening is not wide enough to cup the object. Raise `CLAW_OPEN` from 125, say to 135, so the opening is wider and catching the ball is easier; above 150 the fingers reach the open limit. `CLAW_CLOSE` is already at 65 — a weak hold means the servo lacks torque, and pushing the angle lower only makes the servo strain and heat up.
