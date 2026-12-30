### Lesson 4: Line-tracking

#### **4.1 Introduction:**

![](media/lesson_intro_04.jpg)

Give the car a black line and it will drive the whole course by itself. The secret is five downward-looking eyes under the chassis. Experiment 1 prints their readings to the serial port so you can watch black and white turn into 0s and 1s; Experiment 2 lets the car run on its own — it can even pivot through a right-angle turn.

#### **4.2 Parts List:**

Components used in this lesson:

| Mini Tracked Tank Robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel I2C line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

**⚠️This set of sensors was fixed in place and its wiring was run during the Chapter 2 assembly. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **4.3 Principle:**

![](media/principle_04_tracking.png)

The tracking sensor judges the ground by reflected light: an emitter shines infrared at the floor and a receiver measures how much bounces back. White paper reflects strongly, black line weakly, and a comparator inside the module turns that difference into a logic level.

##### **4.3.1 Five sensors in a row**

Five sensors sit side by side under the chassis, labelled A to E from left to right. Over black line the output goes low; the code inverts it, so a 1 means that channel sees the line.

The five channels hang off a PCF8574 and are read back as 8 bits in one I2C transaction. The order is not P0–P4: the leftmost sensor is on P4, the other four on P0–P3.

| Reading A B C D E | Line under | Action in code |
| --- | --- | --- |
| 0 0 1 0 0 | center | straight |
| 0 1 1 0 0 | slightly left | gentle left trim |
| 0 1 0 0 0 | left | turn left |
| 1 1 0 0 0, 1 0 0 0 0 | far left | hard left, up to a pivot |
| 0 0 1 1 0 | slightly right | gentle right trim |
| 0 0 0 1 0 | right | turn right |
| 0 0 0 1 1, 0 0 0 0 1 | far right | hard right, up to a pivot |
| 0 0 0 0 0 | none | lost, search in the last direction |

The further out the sensor that sees the line, the larger the deviation and the harder the correction. The three speed levels in Experiment 2 are chosen from this table.

#### **4.4 Experiment 1: Line-Tracking Sensor**

Flip the car over and the side facing the ground carries a row of five small black squares, each holding a pair of infrared tubes: one shines down, the other watches the light that comes back — white reflects, black absorbs it. No driving yet: just print the five channels to the Shell and watch black and white become 0s and 1s.

##### **4.4.1 Expected Behavior:**

After power-on the Shell prints one line every 200 ms, with the five digits matching the five probes from left to right:

```text
A:0  B:0  C:1  D:0  E:0
A:0  B:1  C:1  D:0  E:0
A:0  B:1  C:0  D:1  E:0
A:1  B:1  C:1  D:1  E:1
```

With the car on white paper all five are 0; put a finger or a strip of black tape under one probe and that position turns 1; press the whole row onto a black line and all five turn 1.

![](media/P_06.png)

##### **4.4.2 Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Line_init(9, 8)

time.sleep(1)

while True:
    A, B, C, D, E = car.Line_get()
    print('A:{}  B:{}  C:{}  D:{}  E:{}'.format(A, B, C, D, E))
    time.sleep_ms(200)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **4.4.3 Flowchart:**

The read sequence has only three steps, but the bit order and the inversion are the two places where it is easiest to go wrong:

![](media/track_read_flow.png)

##### **4.4.4 Code Explanation:**

**(1) Initialize the sensor and let it settle**

```python
car = MiniTrackedTankRobot()
car.Line_init(9, 8)

time.sleep(1)
```

`car.Line_init(9, 8)` takes SCL=IO9, SDA=IO8 in that order, with the PCF8574 address 0x20 fixed inside the library; change these numbers if you rewire. The following `sleep(1)` lets the PCF8574 stabilize after power-on so the first frames are not random.

**(2) One call reads five channels, already inverted**

```python
while True:
    A, B, C, D, E = car.Line_get()
    print('A:{}  B:{}  C:{}  D:{}  E:{}'.format(A, B, C, D, E))
    time.sleep_ms(200)
```

`car.Line_get()` returns all five sensor levels at once, assigned left to right to A-E. The library has already inverted them, so **1 means on the black line and 0 means white** — use the values directly, unlike the Arduino version where you must add `!`. `format` builds one Shell line; `sleep_ms(200)` sets the print interval, lower it to see changes more finely.

#### **4.5 Experiment 2: Line-tracking**

Put the car on a black track, press reset, and it completes a lap on its own: fast on the straights, slowing the inner wheel on gentle curves to hug the line again, and reversing the inner wheel at a right-angle corner to pivot around. The previous lesson only printed the five readings to the Shell; now those readings actually drive the car, and even a lost line can be searched out.

##### **4.5.1 Expected Behavior:**

The Shell below Thonny prints **Line tracking started** once at the beginning and nothing afterwards — the main loop contains no `print()`, and the 5 ms cycle is left to the motors.

| Situation | Behavior |
| --- | --- |
| Car centered on the line | Drives straight at speed 115 |
| Gentle curve | Inner wheel slows down, the body eases back onto the line |
| Right-angle corner | Inner wheel reverses briefly and the car pivots around |
| Running past the end of the line | Pivots to search for the line, continues if found within 1.5 s |
| Completely off the line | Stops after 1.5 s |

![](media/A7.gif)

##### **4.5.2 Test Code:**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Line_init(9, 8)

BASE_SPEED = 115           # Base speed for driving straight
RECOVER_IN = 95            # Inner wheel reverse speed for sharp turns
RECOVER_OUT = 125          # Outer wheel forward speed for sharp turns

last_dir = 0               # 0 = straight, 1 = line on the left, 2 = line on the right
lost_start = 0             # Time the line was first lost, 0 means the line is not lost

car.stop_motor()
print('Line tracking started')
time.sleep(2)              # Same as the Arduino version: start tracking 2 seconds after power-on

while True:
    A, B, C, D, E = car.Line_get()
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    if state != 0:
        lost_start = 0     # On the line: clear the lost-line timer

    if state in (0b00100, 0b01110, 0b11111):
        car.drive(BASE_SPEED, BASE_SPEED)          # Centered: drive straight
        last_dir = 0

    elif state == 0b01100:
        car.drive(85, BASE_SPEED)                  # Drifting left: slow the left wheel
        last_dir = 1

    elif state in (0b01000, 0b11100):
        car.drive(45, RECOVER_OUT)                 # Clearly to the left
        last_dir = 1

    elif state in (0b11000, 0b10000):
        car.drive(-RECOVER_IN, RECOVER_OUT)        # Far left: spin left in place
        last_dir = 1

    elif state == 0b00110:
        car.drive(BASE_SPEED, 85)                  # Drifting right: slow the right wheel
        last_dir = 2

    elif state in (0b00010, 0b00111):
        car.drive(RECOVER_OUT, 45)                 # Clearly to the right
        last_dir = 2

    elif state in (0b00011, 0b00001):
        car.drive(RECOVER_OUT, -RECOVER_IN)        # Far right: spin right in place
        last_dir = 2

    elif state == 0b00000:
        # All five sensors off the line: search in the last known direction
        if lost_start == 0:
            lost_start = time.ticks_ms()

        if time.ticks_diff(time.ticks_ms(), lost_start) < 1500:
            if last_dir == 1:
                car.drive(-RECOVER_IN, RECOVER_OUT)    # The line was on the left
            elif last_dir == 2:
                car.drive(RECOVER_OUT, -RECOVER_IN)    # The line was on the right
            else:
                car.stop_motor()                       # Was driving straight: stop
        else:
            car.stop_motor()                           # Timed out without finding the line: stop

    # Other combinations (e.g. 0b01111, 0b11110) are sensor transitions: keep the last motor command

    time.sleep_ms(5)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **4.5.3 Flowchart:**

The five-bit code `state` is the fork in the whole program; look at this diagram before reading the `if / elif` chain below:

![](media/track_car_flow.png)

##### **4.5.4 Code Explanation:**

**(1) Pack five channels into a byte; clear the timer on line**

```python
while True:
    A, B, C, D, E = car.Line_get()
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    if state != 0:
        lost_start = 0     # On the line: clear the lost-line timer
```

The library's readings are already inverted. A is the highest bit and E the lowest, so shifting and OR-ing produces a 0-31 `state` that every later branch inspects. As long as `state` is not zero, `lost_start` is cleared — that round of line-loss counting is cancelled.

**(2) Left and right each have three levels of correction**

```python
    if state in (0b00100, 0b01110, 0b11111):
        car.drive(BASE_SPEED, BASE_SPEED)          # Centered: drive straight
        last_dir = 0

    elif state == 0b01100:
        car.drive(85, BASE_SPEED)                  # Drifting left: slow the left wheel
        last_dir = 1

    elif state in (0b01000, 0b11100):
        car.drive(45, RECOVER_OUT)                 # Clearly to the left
        last_dir = 1

    elif state in (0b11000, 0b10000):
        car.drive(-RECOVER_IN, RECOVER_OUT)        # Far left: spin left in place
        last_dir = 1

    elif state == 0b00110:
        car.drive(BASE_SPEED, 85)                  # Drifting right: slow the right wheel
        last_dir = 2

    elif state in (0b00010, 0b00111):
        car.drive(RECOVER_OUT, 45)                 # Clearly to the right
        last_dir = 2

    elif state in (0b00011, 0b00001):
        car.drive(RECOVER_OUT, -RECOVER_IN)        # Far right: spin right in place
        last_dir = 2
```

`car.drive(left, right)` takes signed wheel speeds; negatives mean reverse. Three channels on the line means the car is centered, so both wheels run at `BASE_SPEED`. A small left deviation drops the left wheel to 85; more drops it to 45 and raises the right to 125; severe deviation reverses the left at 95 while the right runs at 125, pivoting left. Right-side groups mirror this — **the argument order is left wheel first**, and swapping it makes the car turn the wrong way. Each branch writes 1 or 2 into `last_dir` for the lost-line search.

**(3) All five off line: search in the remembered direction for 1.5 s**

```python
    elif state == 0b00000:
        # All five sensors off the line: search in the last known direction
        if lost_start == 0:
            lost_start = time.ticks_ms()

        if time.ticks_diff(time.ticks_ms(), lost_start) < 1500:
            if last_dir == 1:
                car.drive(-RECOVER_IN, RECOVER_OUT)    # The line was on the left
            elif last_dir == 2:
                car.drive(RECOVER_OUT, -RECOVER_IN)    # The line was on the right
            else:
                car.stop_motor()                       # Was driving straight: stop
        else:
            car.stop_motor()                           # Timed out without finding the line: stop
```

The first all-zero frame records `time.ticks_ms()`; `time.ticks_diff()` computes elapsed time and remains correct across timer wraparound. Within 1500 ms the car keeps turning in the direction `last_dir` remembers; after that it stops. Unlisted transition states (such as `0b01111`) do nothing and keep the previous motor command, so the body does not jerk.

**(4) 5 ms control period**

```python
    time.sleep_ms(5)
```

`sleep_ms(5)` fixes a 5 ms (200 Hz) cycle: smaller makes steering more sensitive, larger makes it calmer but slower to react. The speeds in the branches were tuned for this period, so changing it means revisiting them.

#### **4.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Expander | PCF8574, I2C to 8-bit parallel |
| I2C address | 0x20 (A2 A1 A0 tied low) |
| SDA / SCL | IO8 / IO9 |
| Channels used | 5: P4 P0 P1 P2 P3 (left to right) |
| Logic | reads 0 on black line, inverted to 1 in code |

#### **4.7 Wiring:**

| Signal | Development board GPIO | Note |
| --- | :---: | --- |
| SDA | IO8 | Shared with the dot matrix DIN; the dot matrix is not used in this lesson |
| SCL | IO9 | Shared with the dot matrix CLK; the dot matrix is not used in this lesson |
| VCC | 5V | Supplied by the expansion board |
| GND | GND | Common ground |

Experiment 2 also requires the left and right wheel motors to be connected:

| Signal | Development board GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

![](media/PRO6.png)

#### **4.8 Troubleshooting:**

##### **4.8.1 Experiment: Line-Tracking Sensor**

(1) Clicking Run in Thonny raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library was not saved to the board. Use Thonny's **Save to board** to put `mini_tracked_tank_robot.py` into the `lib/` directory and run it again.

(2) The five numbers in the Shell below Thonny stay at 0 even when a finger is placed under a probe. First check whether the 4P plug of the line-tracking board is pushed all the way in, then check whether SDA and SCL are swapped — in the code `car.Line_init(9, 8)` means SCL = IO9 and SDA = IO8, and a reversed I2C connection will not burn the board but will not read back a single byte either.

(3) Readings that jump occasionally are usually caused by the probes sitting too high above the ground or by strong ambient light. Line tracking works on reflected light, so keep the probes 5–8 mm above the floor; direct midday sunlight makes them read white all the time, so move into the shade or shade the sensor and try again.

(4) A Shell `NameError: name 'A' isn't defined` means A is being printed before `A, B, C, D, E = car.Line_get()` has run; put the probe-reading line before the print.

##### **4.8.2 Experiment: Line-tracking**

(1) Running the code raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library is not on the board; use Thonny's **Save to board** to put the library file into the `lib/` directory and run it again.

(2) The car weaves left and right on a straight line. First lower `BASE_SPEED` from 115, for example to 100, and try again; at the same time check whether the probes sit too far above the ground — mounted high, the reflection is weak and the heading drifts easily.

(3) The car cuts the inside of a gentle curve and shoots off. Gentle curves use the fixed line-tracking speed, not `RECOVER_OUT` (only sharp turns and line-search recovery use it); lower that fixed speed or tune the sensor thresholds instead.

(4) On a right-angle corner the car pivots but cannot get round. Raise `RECOVER_IN` from 95 to 110 so the reversed side pulls harder.

(5) The car turns the opposite way altogether. First check whether the A and B motor wires are swapped — just swap the 2P plugs of the two motors, no code change needed; if the wiring is fine, check the two arguments of `car.drive()`, which is defined as `car.drive(left, right)`, and written the other way round the car turns the opposite way.

(6) After leaving a corner the car spins around and cannot find the line: once all five probes read 0 it searches in the direction remembered in `last_dir` for 1.5 seconds, then stops. If it loses the line often on that stretch, increase the search timeout from 1500 to 2000.
