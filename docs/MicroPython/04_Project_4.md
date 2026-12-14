### Project 4: Ultrasonic Obstacle Avoidance

#### **1. Introduction:**

![](media/intro_04.jpg)

The ultrasonic module as eyes, the servo as a neck, the motors as legs, and the dot matrix as a face — for the first time all four components appear together: the car looks at the road itself and decides which way to go around. It follows a single rule: anything within 15 cm ahead counts as an obstacle, so it stops, measures each side in turn, and heads toward whichever side is more open.


#### **2. Parts List:**
Components used in this lesson:

| Ultrasonic module ×1 | 9G servo (180°, with cross arm) ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_13.png) | ![](../media/kit_04.png) |
| Mini Tracked Tank Robot bottom assembly ×1 | 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_02.png) | ![](../media/kit_06.png) | ![](../media/kit_03.png) |

**⚠️These components were already installed on the car in Chapter 2. This table is for reference only, so there is no need to remove and reinstall them; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Ultrasonic | Trig = IO13, Echo = IO12 |
| Pan-tilt servo | IO42, 50 Hz, pulse width 500–2500 µs corresponds to 0–180° |
| Obstacle threshold | CLOSE_DISTANCE = 15 (≤ 15 cm counts as an obstacle) |
| Left/right ranging angles | Left 180°, right 0°, return to center 90° after measuring |
| Servo settling delay | 300 ms after each turn |
| Straight-line speed | `car.forward(150, 150)` |
| Turning speed | `car.left(255, 255)` / `car.right(255, 255)` for 500 ms |
| Dot matrix pins | CLK = IO9, DIN = IO8 |
| Debug output | Thonny Shell (USB REPL, 115200) |

#### **4. Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Ultrasonic | Trig / Echo | IO13 / IO12 |
| Pan-tilt servo | Signal | IO42 |
| Left motor (channel A AIN/AEN) | Direction / speed | IO38 / IO21 |
| Right motor (channel B BIN/BEN) | Direction / speed | IO40 / IO41 |
| Dot matrix | CLK / DIN | IO9 / IO8 |

> **Note**: the components in the wiring diagram are only there to explain the wiring relationship; when you wire it up, there is no need to take the ultrasonic module's housing apart.

> **Note**: MicroPython's `PWM` uses hardware channels, so the servo and the motors can output at the same time and there is no need to allocate a separate timer as in Arduino; after `car.Servo_init(42)` creates the channel, `car.Servo_set_angle()` can be called directly.

![](media/PRO4.png)

#### **5. Flowchart:**

The main loop has only one decision chain: first measure ahead, and if it is far enough, drive on; if not, stop, take a look left and right, turn toward the wider side, and go back to ranging.

![](media/avoid_flow.png)

#### **6. Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Ultrasonic_init(13, 12)
car.Servo_init(42)
car.Matrix_init(9, 8)

CLOSE_DISTANCE = 15        # Anything closer than 15 cm counts as an obstacle

heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
alert = bytes([
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5F,
    0x5F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
])
look_left = bytes([
    0x00, 0x00, 0x3C, 0x4E, 0x4E, 0x42, 0x3C, 0x00,
    0x00, 0x3C, 0x4E, 0x4E, 0x42, 0x3C, 0x00, 0x00
])
look_right = bytes([
    0x00, 0x00, 0x3C, 0x42, 0x4E, 0x4E, 0x3C, 0x00,
    0x00, 0x3C, 0x42, 0x4E, 0x4E, 0x3C, 0x00, 0x00
])

car.stop_motor()
car.Matrix_display(heart)

while True:
    distance = car.Ultrasonic_distance()
    print('Distance ahead: ', distance, 'cm')

    if 0 < distance <= CLOSE_DISTANCE:
        # Obstacle: stop first and show the exclamation mark
        car.stop_motor()
        car.Matrix_display(alert)
        time.sleep_ms(150)

        # Swing the pan-tilt servo to one side and measure that side
        car.Matrix_display(look_left)
        car.Servo_set_angle(180)
        time.sleep_ms(300)
        left_distance = car.Ultrasonic_distance()
        time.sleep_ms(100)

        # Swing the pan-tilt servo to the other side and measure that side
        car.Matrix_display(look_right)
        car.Servo_set_angle(0)
        time.sleep_ms(300)
        right_distance = car.Ultrasonic_distance()
        time.sleep_ms(100)

        car.Servo_set_angle(90)

        # Turn towards the side with more space
        if right_distance > left_distance:
            car.right(255, 255)
        else:
            car.left(255, 255)
        time.sleep_ms(500)
    else:
        # No obstacle: keep driving straight
        car.Matrix_display(heart)
        car.forward(150, 150)

    time.sleep_ms(100)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Expected Behavior:**
After power-on the pan-tilt returns to center, the dot matrix shows a heart, the car drives straight, and the Shell prints **Front distance: XX cm** every round:

1. **No obstacle** (distance > 15 cm): keep driving straight, heart on the dot matrix.
2. **Obstacle detected** (distance ≤ 15 cm): stop, the exclamation mark flashes on the dot matrix; the pan-tilt first turns to one side, the dot matrix shows the **look-left** icon and a distance is measured, then it turns to the other side, shows the **look-right** icon and measures again; after comparing the two distances it turns for 500 ms toward the side with more space, then returns to center and continues straight.

If the car can go around the obstacle ahead and does not keep pushing against it, and the dot matrix state changes with each action, it is working correctly.

![](media/A4.gif)

![](media/P_04.png)

#### **8. Code Explanation:**

**(1) `0 < distance` filters invalid readings**

```python
while True:
    distance = car.Ultrasonic_distance()
    print('Distance ahead: ', distance, 'cm')

    if 0 < distance <= CLOSE_DISTANCE:
```

`car.Ultrasonic_distance()` returns 0 out of range; without this check, an empty road ahead is treated as an obstacle and the car stops to look left and right. The sensor's lower limit is 2 cm, so the check never hides a genuinely close obstacle. Keeping the threshold in `CLOSE_DISTANCE` means changing sensitivity only touches one line.

**(2) Wait for the servo before measuring**

```python
        # Swing the pan-tilt servo to one side and measure that side
        car.Matrix_display(look_left)
        car.Servo_set_angle(180)
        time.sleep_ms(300)
        left_distance = car.Ultrasonic_distance()
        time.sleep_ms(100)

        # Swing the pan-tilt servo to the other side and measure that side
        car.Matrix_display(look_right)
        car.Servo_set_angle(0)
        time.sleep_ms(300)
        right_distance = car.Ultrasonic_distance()
        time.sleep_ms(100)

        car.Servo_set_angle(90)
```

`car.Servo_set_angle(180)` only sets a target; the `sleep_ms(300)` afterwards gives the pan time to reach it — measuring early reads a diagonal direction. The left reading goes into `left_distance`, and the right side does the same. The `sleep_ms(100)` between readings lets the previous ping fade; `car.Servo_set_angle(90)` recenters the pan so the next forward drive is not looking sideways.

**(3) Pick the side with more room**

```python
        # Turn towards the side with more space
        if right_distance > left_distance:
            car.right(255, 255)
        else:
            car.left(255, 255)
        time.sleep_ms(500)
```

Whichever side has the larger reading is clearer, so `car.right(255, 255)` or `car.left(255, 255)` pivots at full speed for 500 ms; a longer time turns further. A tie falls to `else` and turns left, giving a definite behavior when both sides are blocked. The `sleep_ms(100)` at the end of the loop sets the measuring rhythm.

#### **9. Troubleshooting:**

(1) The pan-tilt turned, but the measurement is not of the side. In most cases the distance was measured before the servo reached the position after `car.Servo_set_angle(180)` or `car.Servo_set_angle(0)`. Do not omit the `time.sleep_ms(300)` after each turn in the code: wait 300 ms for the pan-tilt to settle before reading, and then the reading matches the direction.

(2) The car tilts its head while driving straight and the ultrasonic sensor looks sideways, because `car.Servo_set_angle(90)` was forgotten after measuring the two sides. Add that line after comparing the two distances, and the next straight run looks straight ahead.

(3) A Shell `ImportError` means the library was not saved to the `lib/` directory on the board; if a pin-related `OSError` is reported, check whether the initialization pins IO13/IO12, IO42, and IO9/IO8 are being used twice, so that two components do not fight over the same line.
