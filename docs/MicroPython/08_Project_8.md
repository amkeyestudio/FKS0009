### Project 8: Servo Control

#### **1. Introduction:**

![](media/intro_08.jpg)

In the obstacle avoidance of Lesson 4 the car turned its head left and right to take a look — the part doing the turning was this small servo, with the ultrasonic module on a pan-tilt bracket so the sensor swept along with it. This lesson sweeps it on its own from 0° to 180° and back, so you can see how the angle matches the pulse width.


#### **2. Parts List:**
Components used in this lesson:

| 9G servo (180°, with cross arm) ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The servo was centered at 90° and installed in Chapter 2. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Model | 9G micro servo, 180° travel |
| Signal pin | IO42 |
| Control frequency | 50 Hz (20 ms period) |
| Pulse width range | 500–2500 µs |
| Angle mapping | 500 µs ≈ 0°, 1500 µs ≈ 90°, 2500 µs ≈ 180° |
| Sweep step | One degree per step, 15 ms between steps |
| Full-sweep time | About 2.7 s (180 degrees × 15 ms) |

#### **4. Wiring:**

| Servo wire | Color (typical) | Connects to |
| --- | --- | --- |
| Signal | Orange / yellow | IO42 |
| Power | Red | 5V |
| Ground | Brown / black | GND |

![](media/7201.jpg)

![](media/PRO8.png)

#### **5. Schematic:**

The **angle** of a servo is not a number but the width of a high level. One pulse arrives every 20 ms and the high level lasts 0.5–2.5 ms, from which the servo works out the target angle:

![](media/servo_pwm.png)

#### **6. Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

STEP_MS = 15               # Delay for each degree of rotation, smaller is faster

car = MiniTrackedTankRobot()

# This lesson only moves the pan-tilt servo, but the motors and the gripper still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating gripper signal picks up interference from the pan-tilt PWM
car.Motor_init()
car.stop_motor()
car.Claw_init(11)
car.Claw_set_angle(65)

car.Servo_init(42)
car.Servo_set_angle(0)
time.sleep(1)

while True:
    for angle in range(0, 181):        # 0 deg -> 180 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(180, -1, -1):   # 180 deg -> 0 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Code Explanation:**

**(1) Idle parts still need a fixed level**

```python
# This lesson only moves the pan-tilt servo, but the motors and the gripper still need fixed levels:
# With floating driver inputs the B-channel wheels creep, and a floating gripper signal picks up interference from the pan-tilt PWM
car.Motor_init()
car.stop_motor()
car.Claw_init(11)
car.Claw_set_angle(65)

car.Servo_init(42)
car.Servo_set_angle(0)
time.sleep(1)
```

Only the pan moves in this lesson, but the other outputs cannot float. `car.Motor_init()` plus `car.stop_motor()` brakes the motors — with the driver inputs floating, the right wheel can turn by itself. `car.Claw_init(11)` plus `car.Claw_set_angle(65)` parks the claw at its closed position so the pan's PWM cannot shake it. This setup is not the star of the lesson, but without it the car wanders on its own. `car.Servo_set_angle(0)` establishes a known scan start.

**(2) Sweep and return one degree at a time**

```python
while True:
    for angle in range(0, 181):        # 0 deg -> 180 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)

    for angle in range(180, -1, -1):   # 180 deg -> 0 deg
        car.Servo_set_angle(angle)
        time.sleep_ms(STEP_MS)
    time.sleep_ms(500)
```

`range(0, 181)` counts 0 to 180 (not including 181), writing each angle and waiting `STEP_MS` 15 ms in between. Commanding 180 directly makes the servo rush to the target and the loaded pan shakes; stepping is steady and easy to follow. A half-second pause at the end lets the bracket settle, then `range(180, -1, -1)` walks back with a -1 step. Change 181 to 91 to sweep only half the range.

#### **8. Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Turns to 0° (facing right), stabilizes after a slight jitter |
| 0° → 180° | Swept in about 2.7 s, the ultrasonic sensor scanning from right to left |
| At 180° | Pauses 0.5 s |
| 180° → 0° | Sweeps back in the same 2.7 s |
| Loop | Repeats continuously |

![](media/A8.gif)

#### **9. Troubleshooting:**

(1) The servo does not move at all at power-on. First check whether the signal wire is on IO42 — `car.Servo_init(42)` only recognizes that pin, so a wrong pin or a missing connection means the servo never receives PWM and will not turn; if the Shell below Thonny also reports `OSError`, IO42 is most likely occupied by another program, so restart the board and try again.

(2) Running the code raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library was not saved to the board. Use Thonny's **Save to board** to put the library file into `lib/` and run it again.

(3) A Shell `NameError: name 'STEP_MS' isn't defined` means the line `STEP_MS = 15` was deleted or commented out; put it back and the servo moves again.

(4) The servo moves in jerks, or only sweeps half the range. Check whether `range(0, 181)` has been changed to 91 — that is the half-range version; change it back to 181 for a full 0° to 180°.
