### Project 6: Line-Tracking Sensor

#### **1. Introduction:**

Flip the car over and the side facing the ground carries a row of five small black squares, each holding a pair of infrared tubes: one shines down, the other watches the light that comes back — white reflects, black absorbs it. No driving yet: just print the five channels to the Shell and watch black and white become 0s and 1s.


#### **2. Parts List:**
Components used in this lesson:

| Mini Tracked Tank Robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel IIC line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

> ⚠️ **This set of sensors was fixed in place and its wiring was run during the Chapter 2 assembly. This table is for reference only, so there is no need to remove anything; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Expander chip | PCF8574, I2C to 8-bit parallel |
| I2C address | 0x20 (A2 A1 A0 all tied to ground) |
| SDA / SCL | IO8 / IO9 |
| Bus rate | 400 kHz (fast mode) |
| Channels used | 5: P4 P0 P1 P2 P3 (left → right) |
| Level logic | Reads 0 on a black line; the code inverts it to 1 |
| Print period | 200 ms |

#### **4. Wiring:**

| Signal | Controller GPIO | Note |
| --- | :---: | --- |
| SDA | IO8 | Shared with the dot matrix DIN; the dot matrix is not used in this lesson |
| SCL | IO9 | Shared with the dot matrix CLK; the dot matrix is not used in this lesson |
| VCC | 5V | Supplied by the expansion board |
| GND | GND | Common ground |

![](media/PRO6.png)

#### **5. Flowchart:**

The read sequence has only three steps, but the bit order and the inversion are the two places where it is easiest to go wrong:

![](media/track_read_flow.png)

#### **6. Test Code:**
> ⚠️ **Before uploading the code, upload `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.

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

#### **7. Code Explanation:**
**(1) Import the library, create the object**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
```

- As in previous lessons, take the `MiniTrackedTankRobot` class from the board-level library and create the `car` object, which supplies the line-tracking readings.
- The library file must first be uploaded to the board's `lib/` directory, otherwise the import fails.

**(2) Init line tracking**

```python
car.Line_init(9, 8)

time.sleep(1)
```

- `car.Line_init(9, 8)` sets the line-tracking I2C bus to SCL = IO9 and SDA = IO8 (PCF8574 address 0x20 is hard-coded in the library), SCL first, SDA second.
- The following `time.sleep(1)` waits one second for the PCF8574 to settle after power-on before the first read, avoiding garbage in the first few frames.

**(3) Read the five probes**

```python
    A, B, C, D, E = car.Line_get()
```

- `car.Line_get()` returns the levels of all five probes at once, assigned left to right to A through E.
- The library has inverted the levels internally: 1 means the probe is over a black line, 0 a white surface; use the values directly, no further inversion needed.

**(4) Print, and the delay**

```python
    print('A:{}  B:{}  C:{}  D:{}  E:{}'.format(A, B, C, D, E))
    time.sleep_ms(200)
```

- `format` fills the five values into the string so the Shell prints one line at a time, easy to read side by side.
- `time.sleep_ms(200)` prints once every 200 ms; make it smaller for a finer view. Put a finger under one probe and its position jumps from 0 to 1.

#### **8. Expected Behavior:**
After power-on the Shell prints one line every 200 ms, with the five digits matching the five probes from left to right:

```text
A:0  B:0  C:1  D:0  E:0
A:0  B:1  C:1  D:0  E:0
A:0  B:1  C:0  D:1  E:0
A:1  B:1  C:1  D:1  E:1
```

With the car on white paper all five are 0; put a finger or a strip of black tape under one probe and that position turns 1; press the whole row onto a black line and all five turn 1.

![](media/P_06.png)

#### **9. Troubleshooting:**

(1) Clicking Run in Thonny raises `ImportError: no module named 'mini_tracked_tank_robot'`, which means the board-level library was not saved to the board. Use Thonny's **Save to board** to put `mini_tracked_tank_robot.py` into the `lib/` directory and run it again.

(2) The five numbers in the Shell below Thonny stay at 0 even when a finger is placed under a probe. First check whether the 4P plug of the line-tracking board is pushed all the way in, then check whether SDA and SCL are swapped — in the code `car.Line_init(9, 8)` means SCL = IO9 and SDA = IO8, and a reversed I2C connection will not burn the board but will not read back a single byte either.

(3) Readings that jump occasionally are usually caused by the probes sitting too high above the ground or by strong ambient light. Line tracking works on reflected light, so keep the probes 5–8 mm above the floor; direct midday sunlight makes them read white all the time, so move into the shade or shade the sensor and try again.

(4) A Shell `NameError: name 'A' isn't defined` means A is being printed before `A, B, C, D, E = car.Line_get()` has run; put the probe-reading line before the print.
