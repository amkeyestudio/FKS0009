### Lesson 3: Ultrasonic Sensing

#### **3.1 Introduction:**

![](media/intro_03.jpg)

How does the car see the world? With a small module that shouts 40 kHz bursts — far above human hearing — and times the echo to work out how far away something is. This lesson puts it to three uses: reporting distance (Experiment 1), dodging obstacles (Experiment 2), and following you around (Experiment 3). One pair of eyes, three personalities.

#### **3.2 Parts List:**

Parts used in this lesson:

| Ultrasonic module ×1 | 9G servo (180°, with cross arm) ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_13.png) | ![](../media/kit_04.png) |
| Mini tracked tank robot chassis ×1 | 8×16 LED dot matrix ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_02.png) | ![](../media/kit_06.png) | ![](../media/kit_03.png) |

**⚠️These parts were installed on the car in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. For the complete kit, see the parts list in Section 1.4.**

#### **3.3 Principle:**

![](media/principle_03_ultrasonic.svg)

The HC-SR04 measures time: it sends a burst of sound and starts timing, then stops when the echo returns. The speed of sound is known, so the round-trip time gives the distance. The module works at 40 kHz, above the range of human hearing.

##### **3.3.1 Timing**

![](media/principle_03_timing.svg)

A high pulse of at least 10 µs on Trig makes the module emit eight cycles at 40 kHz; it then raises Echo and keeps it high until the echo arrives. That high period is the sound's round-trip time — it does not include the eight transmit cycles (about 200 µs).

##### **3.3.2 From time to centimetres**

Sound travels at roughly 340 m/s, or 0.034 cm/µs. Multiplying the Echo width by that figure gives the round-trip distance; halve it for one way:

distance(cm) = t(µs) × 0.034 / 2

At t = 588 µs, 588 × 0.034 = 20 cm is the total round trip, and 20 / 2 = 10 cm is the distance to the obstacle.

##### **3.3.3 Blind zone**

The module has separate transmitter and receiver transducers; after sending it must wait for the residual vibration to decay before the receiver listens. That recovery corresponds to about 2 cm, so anything closer reads as a jumping value or 0. The far end is 300 cm; beyond it no usable echo returns and the program treats the reading as 0.

#### **3.4 Experiment 1: Ultrasonic Distance Measurement**

A bat in a pitch-black cave shouts once and listens for the echo to tell whether there is a wall ahead. The ultrasonic module does the same thing with a 40 kHz sound human ears cannot hear. This lesson does no judging and no obstacle avoidance — it simply reads the distance steadily and prints a line to the Shell every second.

##### **3.4.1 Expected Behavior:**

With the Shell below Thonny open, one distance value is printed every second in the format **Distance: XX cm**:

- When there is no obstacle directly ahead, or the distance is beyond 300 cm, it shows **Distance: 0 cm**;
- When you move your hand or a book in front of the car, the value follows the distance: it gets smaller as the object comes closer and larger as it moves away.

![](media/P_03.png)

##### **3.4.2 Test Code:**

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

##### **3.4.3 Code Explanation:**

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

#### **3.5 Experiment 2: Ultrasonic Obstacle Avoidance**

![](media/intro_04.jpg)

The ultrasonic module as eyes, the servo as a neck, the motors as legs, and the dot matrix as a face — for the first time all four components appear together: the car looks at the road itself and decides which way to go around. It follows a single rule: anything within 15 cm ahead counts as an obstacle, so it stops, measures each side in turn, and heads toward whichever side is more open.

##### **3.5.1 Expected Behavior:**

After power-on the pan-tilt returns to center, the dot matrix shows a heart, the car drives straight, and the Shell prints **Front distance: XX cm** every round:

1. **No obstacle** (distance > 15 cm): keep driving straight, heart on the dot matrix.
2. **Obstacle detected** (distance ≤ 15 cm): stop, the exclamation mark flashes on the dot matrix; the pan-tilt first turns to one side, the dot matrix shows the **look-left** icon and a distance is measured, then it turns to the other side, shows the **look-right** icon and measures again; after comparing the two distances it turns for 500 ms toward the side with more space, then returns to center and continues straight.

If the car can go around the obstacle ahead and does not keep pushing against it, and the dot matrix state changes with each action, it is working correctly.

![](media/A4.gif)

![](media/P_04.png)

##### **3.5.2 Test Code:**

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

##### **3.5.3 Flowchart:**

The main loop has only one decision chain: first measure ahead, and if it is far enough, drive on; if not, stop, take a look left and right, turn toward the wider side, and go back to ranging.

![](media/avoid_flow.png)

##### **3.5.4 Code Explanation:**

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

#### **3.6 Experiment 3: Ultrasonic Following**

![](media/intro_05.jpg)

Experiment 2 goes around obstacles; this lesson does the opposite and makes it actively follow a person. Hold a hand 30 to 50 cm in front and it follows; 10 to 30 cm it waits; under 10 cm it backs away; take the hand away and it stops with a question mark on the dot matrix.

##### **3.6.1 Expected Behavior:**

Four gestures made in front of the car produce four kinds of feedback:

| Hand movement | Distance reading | Car behavior | dot matrix |
| --- | --- | --- | --- |
| Hold at 30–50 cm | 30–50 | Follow forward | Heart |
| Hold at 10–30 cm | 10–30 | Stop | Smiley |
| Move within 10 cm | Less than 10 | Back up | Down arrow |
| Take your hand away | 0 or more than 50 | Stop | Question mark |

![](media/A5.gif)

If the car rushes forward as you get closer, first check whether the two ultrasonic wires are swapped: swapping Trig and Echo keeps the reading at 0.

##### **3.6.2 Test Code:**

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

##### **3.6.3 Flowchart:**

The main loop has only one decision chain, and each of the four bands corresponds to a set of actions:

![](media/follow_flow.png)

##### **3.6.4 Code Explanation:**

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

#### **3.7 Parameters:**

| Item | Parameter |
| --- | --- |
| Module | HC-SR04 ultrasonic distance module |
| Trig / Echo | IO13 / IO12 |
| Trigger pulse | 10 µs |
| Range | 2–300 cm, out of range returns 0 |
| pan-tilt servo | IO42, 50 Hz, 500–2500 µs for 0–180° |
| dot matrix | CLK = IO9, DIN = IO8 |

#### **3.8 Wiring:**

Shared ultrasonic wiring for all three experiments:

| Ultrasonic pin | Controller GPIO |
| --- | :---: |
| Trig | IO13 |
| Echo | IO12 |

Experiments 2 and 3 also use the pan-tilt servo and the motors, and both use the dot matrix:

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| pan-tilt servo (Exp. 2) | Signal | IO42 |
| Left motor (channel A, AIN/AEN) | Direction / speed | IO38 / IO21 |
| Right motor (channel B, BIN/BEN) | Direction / speed | IO40 / IO41 |
| dot matrix | CLK / DIN | IO9 / IO8 |

- ⚠️**Note**: the components in the wiring diagrams only illustrate the connections; you do not need to open the ultrasonic module's housing.

- ⚠️**Note**: the ESP32Servo library calls `ESP32PWM::allocateTimer(0)` to give the servo its own timer, avoiding a conflict with the motor PWM.

**Experiment 1:**

![](media/HC-SR04.png)

**Experiment 2:**

![](media/PRO4.png)

**Experiment 3:**

![](media/PRO5.png)

#### **3.9 Troubleshooting:**

##### **3.9.1 Experiment: Ultrasonic Distance Measurement**

(1) The reading in the Shell below Thonny is always **Distance: 0 cm**, and it does not change even with a hand in front of the sensor. First unplug the 4P connector of the ultrasonic module and plug it in again, making sure it is pushed all the way in and not reversed. In the code `car.Ultrasonic_init(13, 12)` means Trig is on IO13 and Echo on IO12; if the two wires are swapped no echo can be measured and the reading stays at 0. Ranging is only working normally when the value gets smaller as your hand approaches, gets larger as it moves away, and does not jump about much.

(2) If the value jumps wildly up and down, check whether something was moving in front of the sensor head while the measurement was taken and whether the surroundings are very noisy. Also, do not remove `time.sleep(1)`: the 1-second interval is what lets the previous echo finish, and if the loop runs too fast the two echoes overlap and the readings jump as well.

(3) If the Shell reports `ImportError` and not a single distance line is printed, the board-level library was not saved to the `lib/` directory on the board. Save `mini_tracked_tank_robot.py` there and run it again.

(4) If the Shell reports `NameError: name 'distance' isn't defined`, the line `distance = car.Ultrasonic_distance()` was left out of the loop while `print` still uses it. Put the distance-reading line back into the loop so that `print('Distance:', distance, 'cm')` has a value to print.

##### **3.9.2 Experiment: Ultrasonic Obstacle Avoidance**

(1) The pan-tilt turned, but the measurement is not of the side. In most cases the distance was measured before the servo reached the position after `car.Servo_set_angle(180)` or `car.Servo_set_angle(0)`. Do not omit the `time.sleep_ms(300)` after each turn in the code: wait 300 ms for the pan-tilt to settle before reading, and then the reading matches the direction.

(2) The car tilts its head while driving straight and the ultrasonic sensor looks sideways, because `car.Servo_set_angle(90)` was forgotten after measuring the two sides. Add that line after comparing the two distances, and the next straight run looks straight ahead.

(3) A Shell `ImportError` means the library was not saved to the `lib/` directory on the board; if a pin-related `OSError` is reported, check whether the initialization pins IO13/IO12, IO42, and IO9/IO8 are being used twice, so that two components do not fight over the same line.

##### **3.9.3 Experiment: Ultrasonic Following**

(1) The closer your hand gets, the more the car rushes forward. First check whether the two ultrasonic wires are swapped: in the code `car.Ultrasonic_init(13, 12)` means Trig is on IO13 and Echo on IO12, and if they are swapped the reading stays at 0 and the actions become chaotic. Swap the two signal wires of the 4P connector back and check whether the **Current distance** in the Shell below Thonny is correct.

(2) When your hand waves slightly near the 30 cm boundary the car keeps twitching between driving forward and stopping, because the thresholds are too close together. Leave some margin between `SAFE_DISTANCE = 30` and `MAX_DISTANCE = 50`; do not put the two lines too close, and with a steadier reading the twitching stops.

(3) The car keeps showing the question mark and does not move. First check whether **Current distance** in the Shell is 0 or larger than `MAX_DISTANCE` (50 cm); both cases fall into the target-lost `else`. Move your hand to somewhere between 10 and 50 cm and try again, or raise `MAX_DISTANCE` to 60 if you want to follow from farther away.

(4) A Shell `ImportError` means the board-level library was not saved to the `lib/` directory on the board; `NameError: name 'SAFE_DISTANCE' isn't defined` means the names of the three threshold constants have diverged. Make `SAFE_DISTANCE = 30`, `CLOSE_DISTANCE = 10`, and `MAX_DISTANCE = 50` before the loop match the names used below.
