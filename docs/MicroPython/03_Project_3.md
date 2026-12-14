### Project 3: Ultrasonic Distance Measurement

#### **1. Introduction:**

![](media/intro_03.jpg)

A bat in a pitch-black cave shouts once and listens for the echo to tell whether there is a wall ahead. The ultrasonic module does the same thing with a 40 kHz sound human ears cannot hear. This lesson does no judging and no obstacle avoidance — it simply reads the distance steadily and prints a line to the Shell every second.


#### **2. Parts List:**
Components used in this lesson:

| Ultrasonic module ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The ultrasonic module was already installed together with the pan-tilt in Chapter 2. This table is for reference only, so there is no need to disassemble it; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Module | HC-SR04 ultrasonic ranging module |
| Trig (trigger pin) | IO13 |
| Echo (echo pin) | IO12 |
| Trigger pulse width | 10 µs |
| Effective range | 2–300 cm (0 is returned when out of range) |
| Measurement period | 1000 ms |
| Debug output | Thonny Shell (USB REPL, 115200) |


#### **4. Wiring:**

| Ultrasonic pin | Controller GPIO |
| --- | :---: |
| Trig | IO13 |
| Echo | IO12 |

> **Note**: the components in the wiring diagram are only there to explain the wiring relationship; when you wire it up, there is no need to take the ultrasonic module's housing apart.

![](media/HC-SR04.png)

#### **5. Schematic:**

A single measurement is assembled from three timing stages, and the width of Echo is exactly the **round-trip time of the sound**:

![](media/ultrasonic_flow.png)

#### **6. Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Ultrasonic_init(13, 12)

while True:
    distance = car.Ultrasonic_distance()
    print('Distance: ', distance, 'cm')
    time.sleep(1)           # One measurement per second
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::
#### **7. Expected Behavior:**
With the Shell below Thonny open, one distance value is printed every second in the format **Distance: XX cm**:

- When there is no obstacle directly ahead, or the distance is beyond 300 cm, it shows **Distance: 0 cm**;
- When you move your hand or a book in front of the car, the value follows the distance: it gets smaller as the object comes closer and larger as it moves away.

![](media/P_03.png)

#### **8. Code Explanation:**

**(1) Initialization tells the library which pins**

```python
car = MiniTrackedTankRobot()
car.Ultrasonic_init(13, 12)
```

`car.Ultrasonic_init(trigger, echo)` puts Trig first and Echo second; the library sets Trig as an output and Echo as an input, sends the pulse, measures the high time and converts it to centimeters using time multiplied by speed of sound divided by 2 — all invisible in the sketch. Change the two numbers if you rewire, and do not skip initialization, or no echo will be read.

**(2) Read, interpret and time the readings**

```python
while True:
    distance = car.Ultrasonic_distance()
    print('Distance: ', distance, 'cm')
    time.sleep(1)           # One measurement per second
```

Out-of-range readings (under 2 or over 300 cm) return 0 — the library prefers reporting invalid over inventing a number. Printed values fall into three groups: 0 means invalid (out of range, no echo, an absorbing surface very close), 2-300 is valid, and wildly varying numbers mean interference (slanted target, soft fabric absorbing sound, another ultrasonic sensor nearby). `time.sleep(1)` sets a one-second period — do not remove it, or overlapping pings scramble the numbers; use `time.sleep_ms(200)` for faster readings.

#### **9. Troubleshooting:**

(1) The reading in the Shell below Thonny is always **Distance: 0 cm**, and it does not change even with a hand in front of the sensor. First unplug the 4P connector of the ultrasonic module and plug it in again, making sure it is pushed all the way in and not reversed. In the code `car.Ultrasonic_init(13, 12)` means Trig is on IO13 and Echo on IO12; if the two wires are swapped no echo can be measured and the reading stays at 0. Ranging is only working normally when the value gets smaller as your hand approaches, gets larger as it moves away, and does not jump about much.

(2) If the value jumps wildly up and down, check whether something was moving in front of the sensor head while the measurement was taken and whether the surroundings are very noisy. Also, do not remove `time.sleep(1)`: the 1-second interval is what lets the previous echo finish, and if the loop runs too fast the two echoes overlap and the readings jump as well.

(3) If the Shell reports `ImportError` and not a single distance line is printed, the board-level library was not saved to the `lib/` directory on the board. Save `mini_tracked_tank_robot.py` there and run it again.

(4) If the Shell reports `NameError: name 'distance' isn't defined`, the line `distance = car.Ultrasonic_distance()` was left out of the loop while `print` still uses it. Put the distance-reading line back into the loop so that `print('Distance:', distance, 'cm')` has a value to print.
