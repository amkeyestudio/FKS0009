### Project 2: Motor Driving and Speed Control

#### **1. Introduction:**

![](media/intro_02.jpg)

In the previous lesson the car was only a glowing ornament; in this lesson it moves on its own for the first time. The board-level library wraps direction and speed control into a few actions — forward, backward, turn left, turn right, stop — and you only give an integer speed; the last stretch ramps the duty cycle up and down so the car builds speed and eases to a stop.


#### **2. Parts List:**
Components used in this lesson:

| DRV8835 motor expansion board ×1 | Mini Tracked Tank Robot bottom assembly ×1 |
| :---: | :---: |
| ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_03.png) |
> ⚠️ **The motors are installed on the chassis at the factory; Chapter 2 only stacks the expansion board onto the controller. This table is for reference only, so there is no need to disassemble anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Channel A (silkscreen AIN/AEN, physical left wheel) | Direction pin IO38, speed pin IO21 |
| Channel B (silkscreen BIN/BEN, physical right wheel) | Direction pin IO40, speed pin IO41 |
| Speed range | −255 to +255 (negative value reverses, 0 stops) |
| Straight-line speed | SPEED_RUN = 150 |
| Turning speed | SPEED_TURN = 150 |
| PWM frequency / resolution | 20 kHz, 16-bit (`duty_u16`, speed 0~255 multiplied by 257) |
| Speed-control demo | Duty cycle 0 → 255 → 0, step 5, 20 ms per step |
| Debug output | Thonny Shell (USB REPL, 115200) |


#### **4. Wiring:**

| Motor | Channel (silkscreen) | Direction pin | Speed pin (PWM) |
| --- | :---: | :---: | :---: |
| Left motor (physical left wheel) | Channel A (AIN/AEN) | IO38 | IO21 |
| Right motor (physical right wheel) | Channel B (BIN/BEN) | IO40 | IO41 |


![](media/Moter_8x16.png)

#### **5. Flowchart:**

The speed is signed; a single branch decides both the direction pin and the duty cycle:

![](media/motor_flow.png)

#### **6. Test Code:**
> ⚠️ **Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Motor_init()
car.Matrix_init(9, 8)

SPEED_RUN = 150
SPEED_TURN = 150

heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
arrow_down = bytes([
    0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7E, 0xFE,
    0xFE, 0x7E, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
])
# Arrow glyph shown on the dot matrix when turning left
arrow_left = bytes([
    0x00, 0x00, 0x00, 0x18, 0x18, 0x18, 0x18, 0x18,
    0x18, 0xFF, 0x7E, 0x3C, 0x18, 0x00, 0x00, 0x00
])
arrow_right = bytes([
    0x00, 0x00, 0x00, 0x18, 0x3C, 0x7E, 0xFF, 0x18,
    0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

car.stop_motor()
car.Matrix_display(smile)
print('Motor driving experiment started')
time.sleep(1)

while True:
    print('Forward (heart icon)')
    car.Matrix_display(heart)
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)

    print('Backward (down arrow)')
    car.Matrix_display(arrow_down)
    car.back(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)

    print('Turn right in place')
    car.Matrix_display(arrow_right)
    car.right(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(1500)
    car.stop_motor()
    time.sleep_ms(500)

    print('Turn left in place')
    car.Matrix_display(arrow_left)
    car.left(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(1500)
    car.stop_motor()
    time.sleep_ms(1000)

    # Speed sweep: duty 0 -> 255 -> 0 with the matrix scrolling in sync
    print('Accelerating: 0 -> 255')
    for duty in range(0, 256, 5):
        car.forward(duty, duty)          # Only forward() sets the direction together with the duty
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)

    print('Decelerating: 255 -> 0')
    for duty in range(255, -1, -5):
        car.forward(duty, duty)
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)

    car.stop_motor()
    print('Stopped, next round in 2 seconds')
    time.sleep(2)
```

#### **7. Code Explanation:**
**(1) Import the library, create the object**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
```

- The `MiniTrackedTankRobot` class from the board-level library wraps the dot matrix, motors, ultrasonic sensor, servos and line tracking; upload the file to the board's `lib/` first or the import fails.
- `time` handles delays.
- Create a `car` object; every action afterwards is issued through it.

**(2) Init motors and dot matrix**

```python
car.Motor_init()
car.Matrix_init(9, 8)
```

- `car.Motor_init()` configures the four motor pins (AIN/AEN/BIN/BEN) as outputs and allocates PWM channels for speed control; without it the motors will not turn.
- `car.Matrix_init(9, 8)` sets dot matrix CLK on IO9 and DIN on IO8, CLK first, DIN second; change both numbers if rewired.

**(3) Speeds as constants, font bitmaps**

```python
SPEED_RUN = 150
SPEED_TURN = 150
```

- Straight and turning speeds promoted to constants: change one place and every action changes. Range −255 to +255; 150 is a measured value that overcomes the starting dead zone — too low and the wheels buzz without turning.
- The `bytes` bitmaps below (heart, direction arrows, smiley) use Lesson 1's format: 16 bytes for 16 columns, giving each action its own icon.

**(4) Drive forward and backward**

```python
while True:
    print('Forward (heart icon)')
    car.Matrix_display(heart)
    car.forward(SPEED_RUN, SPEED_RUN)
    time.sleep(2)
    car.stop_motor()
    time.sleep_ms(500)
```

- `car.forward(left, right)` takes the duty cycles of the left and right wheels; both positive means forward, equal here means a straight line.
- `time.sleep(2)` keeps it moving for 2 s; `car.stop_motor()` zeroes both duty cycles — omit it and the car keeps rushing forward. `sleep_ms(500)` is the pause between segments.
- Backward: replace `car.forward` with `car.back(SPEED_RUN, SPEED_RUN)`; the library inverts the direction pins internally and everything else stays the same.

**(5) Turn in place**

```python
    print('Turn right in place')
    car.Matrix_display(arrow_right)
    car.right(SPEED_TURN, SPEED_TURN)
    time.sleep_ms(1500)
    car.stop_motor()
```

- `car.right()` / `car.left()` drive the two wheels in opposite directions (right turn: left wheel forward, right wheel backward), so the car spins in place instead of a wide arc; parameters are still left/right speeds.
- After 1.5 s of turning you must call `car.stop_motor()` or it keeps turning; raise `sleep_ms(1500)` to turn about half a circle more.

**(6) Duty-cycle speed sweep**

```python
    # Speed sweep: duty 0 -> 255 -> 0 with the matrix scrolling in sync
    print('Accelerating: 0 -> 255')
    for duty in range(0, 256, 5):
        car.forward(duty, duty)          # Only forward() sets the direction together with the duty
        if duty % 20 == 0:
            step = (duty // 20) % 16
            car.Matrix_display(heart[step:] + heart[:step])
        time.sleep_ms(20)
```

- `range(0, 256, 5)` raises duty from 0 to 255 in steps of 5, fed to both wheels via `car.forward(duty, duty)` — used because it also sets the direction forward; the car speeds up smoothly.
- Updated every 20 ms; `step` cycles 0 to 15 with the duty, slicing and wrapping `heart` so it scrolls. Deceleration reverses with `range(255, -1, -5)`; lower `sleep_ms(20)` if the demo feels too slow.

#### **8. Expected Behavior:**
After power-on the smiley is displayed and the car stays stopped; one second later the loop starts and executes in order:

1. Forward for 2 seconds (heart on the dot matrix);
2. Stop for 0.5 seconds (the dot matrix still shows the heart);
3. Backward for 2 seconds (down arrow on the dot matrix);
4. Stop for 0.5 seconds;
5. Turn right in place for 1.5 seconds (left arrow displayed);
6. Stop for 0.5 seconds;
7. Turn left in place for 1.5 seconds (right arrow displayed);
8. Stop for 1 second;
9. Speed control: duty cycle 0→255→0, the car speed changes smoothly with the duty cycle and the heart scrolls in sync;
10. Stop for 2 seconds and return to step 1.

The Shell prints the current action at the same time (115200). If the car runs one round of **forward — backward — right turn — left turn — speed control** and the dot matrix icon follows each action, it is working correctly. If a turn goes the opposite way from what you expect, do not rush to change the program: first check channels A/B and the left/right wheels against the wiring table in 2.3.1.

![](media/A2.gif)

![](media/P_02.png)

#### **9. Troubleshooting:**

(1) The Shell below Thonny reports `ImportError` and neither the dot matrix nor the motors respond. The board-level library was not saved to the `lib/` directory on the board. Save `mini_tracked_tank_robot.py` there and run the code again.

(2) The Shell is clean but the wheels only buzz without turning; in most cases the speed is too low and does not overcome the starting dead zone. `SPEED_RUN = 150` and `SPEED_TURN = 150` in the code are measured values that can actually drive the car; set the speed to that order of magnitude and try again, not something like ten or twenty.

(3) The car moves backward when it should move forward, or turns the wrong way. First check whether the two speed parameters are swapped in the `car.forward()`, `car.back()`, `car.right()`, and `car.left()` calls, then check channels A and B and the left/right wheels against the wiring table. Once you confirm channel A drives the left wheel, the actions become correct.

(4) The Shell reports `NameError: name 'SPEED_RUN' isn't defined`, which usually means the constant was renamed while editing the code but the old name is still used below. Make `SPEED_RUN` and `SPEED_TURN` above the loop and the call sites use the same names.
