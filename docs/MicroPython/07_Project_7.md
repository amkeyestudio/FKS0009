### Project 7: Line Tracking

#### **1. Introduction:**

Put the car on a black track, press reset, and it completes a lap on its own: fast on the straights, slowing the inner wheel on gentle curves to hug the line again, and reversing the inner wheel at a right-angle corner to pivot around. The previous lesson only printed the five readings to the Shell; now those readings actually drive the car, and even a lost line can be searched out.


#### **2. Parts List:**
Components used in this lesson:

| Mini Tracked Tank Robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel IIC line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

**⚠️This lesson adds no new components; everything was already installed in Chapter 2, so nothing needs to be removed. The wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Straight-line speed | 115 |
| Fine-correction speed | inner wheel 85, outer wheel 115 |
| Sharp-turn speed | inner wheel 45, outer wheel 125 |
| Pivot speed | inner wheel reverse 95, outer wheel forward 125 |
| Line-lost memory window | 1500 ms |
| Control period | 5 ms |
| Speed range | −255 to +255 (a negative value means reverse) |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| SDA (line tracking) | IO8 |
| SCL (line tracking) | IO9 |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

#### **5. Flowchart:**

The five-bit code `state` is the fork in the whole program; look at this diagram before reading the `if / elif` chain below:

![](media/track_car_flow.png)

#### **6. Test Code:**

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
#### **7. Code Explanation:**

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

#### **8. Expected Behavior:**
The Shell below Thonny prints **Line following started** once at the beginning and nothing afterwards — the main loop contains no `print()`, and the 5 ms cycle is left to the motors.

| Situation | Behavior |
| --- | --- |
| Car centered on the line | Drives straight at speed 115 |
| Gentle curve | Inner wheel slows down, the body eases back onto the line |
| Right-angle corner | Inner wheel reverses briefly and the car pivots around |
| Running past the end of the line | Pivots to search for the line, continues if found within 1.5 s |
| Completely off the line | Stops after 1.5 s |

![](media/A7.gif)

#### **9. Troubleshooting:**

(1) Running the code raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library is not on the board; use Thonny's **Save to board** to put the library file into the `lib/` directory and run it again.

(2) The car weaves left and right on a straight line. First lower `BASE_SPEED` from 115, for example to 100, and try again; at the same time check whether the probes sit too far above the ground — mounted high, the reflection is weak and the heading drifts easily.

(3) The car cuts the inside of a gentle curve and shoots off. Raise `RECOVER_OUT` from 125 to 135 so the outer wheel spins faster and the body can hug the line again.

(4) On a right-angle corner the car pivots but cannot get round. Raise `RECOVER_IN` from 95 to 110 so the reversed side pulls harder.

(5) The car turns the opposite way altogether. First check whether the A and B motor wires are swapped — just swap the 2P plugs of the two motors, no code change needed; if the wiring is fine, check the two arguments of `car.drive()`, which is defined as `car.drive(left, right)`, and written the other way round the car drives backwards.

(6) After leaving a corner the car spins around and cannot find the line: once all five probes read 0 it searches in the direction remembered in `last_dir` for 1.5 seconds, then stops. If it loses the line often on that stretch, increase the search timeout from 1500 to 2000.
