### Project 7: Line Following

#### **1. Introduction:**

Put the car on a black track, press reset, and it completes a lap on its own: fast on the straights, slowing the inner wheel on gentle curves to hug the line again, and reversing the inner wheel at a right-angle corner to pivot around. The previous lesson only printed the five readings to the Shell; now those readings actually drive the car, and even a lost line can be searched out.


#### **2. Parts List:**
Components used in this lesson:

| Mini Tracked Tank Robot bottom assembly ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |
| 5-channel IIC line-tracking sensor module ×1 |  |  |
| ![](../media/kit_39.png) |  |  |
> ⚠️ **This lesson adds no new components; everything was already installed in Chapter 2, so nothing needs to be removed. The wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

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
> ⚠️ **Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.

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

#### **7. Code Explanation:**
**(1) Import library, init tracking and motors**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Line_init(9, 8)
```

- `MiniTrackedTankRobot` packs motors, line tracking and the servo into one class; `car.Motor_init()` sets up the motor pins first, then `car.Line_init(9, 8)` sets tracking SCL on IO9 and SDA on IO8.
- The order cannot be reversed; change these two numbers if you rewire it.

**(2) Speed constants, lost state, start delay**

```python
BASE_SPEED = 115           # Base speed for driving straight
RECOVER_IN = 95            # Inner wheel reverse speed for sharp turns
RECOVER_OUT = 125          # Outer wheel forward speed for sharp turns

last_dir = 0               # 0 = straight, 1 = line on the left, 2 = line on the right
lost_start = 0             # Time the line was first lost, 0 means the line is not lost

car.stop_motor()
print('Line tracking started')
time.sleep(2)              # Same as the Arduino version: start tracking 2 seconds after power-on
```

- Three speed constants at the top: `BASE_SPEED` rules the straights, `RECOVER_IN` / `RECOVER_OUT` the inner-wheel reverse and outer-wheel forward speeds in a sharp turn.
- `last_dir` remembers which side the line was last on (0 straight, 1 left, 2 right); `lost_start` records when the line was lost, with 0 meaning not lost.
- Starting with `car.stop_motor()` and then `sleep(2)` gives two seconds to get your hands clear so the car does not shoot off at power-on, same as the Arduino version.

**(3) Pack five readings into 5 bits**

```python
    A, B, C, D, E = car.Line_get()
    state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E

    if state != 0:
        lost_start = 0     # On the line: clear the lost-line timer
```

- `car.Line_get()` returns the 0/1 value of all five probes; shifting and OR-ing builds a `state` from 0 to 31, A the most significant bit and E the least, so the 1s show which channels are on the line.
- Every decision below looks only at this one number.
- While `state != 0` (still on the line), `lost_start` is reset to 0, canceling the current line-lost timing.

**(4) Straight, then staged left corrections**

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
```

- `car.drive(left, right)` takes left and right wheel speeds, negative means reverse; middle three channels on the line (`0b00100` etc.) means centered, both wheels at `BASE_SPEED`.
- Drifting left, corrected in three stages: left wheel down to 85 (gentle); then left to 45 with right up to 125; worst case left reverses at 95 (`-RECOVER_IN`) while right runs forward at 125 to pivot left in place.
- Each stage records `last_dir = 1` so the lost-line search knows which way to look; changing these speeds changes how sharply the car steers.

**(5) Staged right corrections**

```python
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

- Exactly symmetrical: right wheel drops to 85, then to 45, then reverses at 95 while the left holds or rises to 125, with `last_dir = 2`.
- Argument order of `car.drive()` is `car.drive(left, right)`; swap them and the car turns the wrong way.

**(6) Search for lost line, control period**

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

    # Other combinations (e.g. 0b01111, 0b11110) are sensor transitions: keep the last motor command

    time.sleep_ms(5)
```

- All five at 0 means the line is lost; the first time this branch is entered `time.ticks_ms()` records the moment.
- `time.ticks_diff()` measures how long ago: under 1500 ms keep turning in the remembered direction (`last_dir` 1 = line was on the left, 2 = on the right, 0 = was straight, stop); beyond that `car.stop_motor()` gives up. `ticks_ms/ticks_diff` are MicroPython's standard-library ms timers and compute the difference correctly across overflow.
- Unlisted transition states (e.g. `0b01111`) do nothing, keeping the previous motor command so the body does not jitter and stall.
- `sleep_ms(5)` fixes a 5 ms control period: smaller for sharper steering, larger for steadier but slower reactions.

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
