### Project 1: 8×16 Dot Matrix Expression Display

#### **1. Introduction:**

![](media/intro_01.jpg)

From a distance it is a picture; up close it is nothing but dots. The 8×16 screen on the front of the car is how it speaks: a heart while it drives, an exclamation mark when it finds an obstacle, a smiley when it scores. In this MicroPython version the board-level library already wraps the driver, so your program only hands over the content — first, light up that face.


#### **2. Parts List:**
Components used in this lesson:

| 8×16 LED dot matrix display ×1 | 8×16 dot matrix fixing bent acrylic plate ×1 |
| :---: | :---: |
| ![](../media/kit_06.png) | ![](../media/kit_10.png) |
| ESP32-S3 development board ×1 | DRV8835 motor expansion board ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_04.png) |
> ⚠️ **The dot matrix was already installed in Chapter 2. This table is for reference only, so there is no need to remove it; the wiring notes below only describe the wiring method for reference and do not require disassembly. See the kit list in 1.4 for the full bill of materials.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Display specification | 8×16 LED dot matrix (8 rows × 16 columns) |
| Signal pins | CLK = IO9, DIN = IO8 |
| Font bitmap format | 16 bytes; each byte covers the 8 rows of one column, bit0 at the top row |
| Display content | Heart 3 s → Smiley 2 s → Smiley scrolling (150 ms per frame) |
| Board-level library | `mini_tracked_tank_robot.py` (must be uploaded to `lib/` on the board) |

#### **4. Wiring:**

The dot matrix needs only two signal lines plus power:

| Dot matrix pin | Controller GPIO |
| --- | :---: |
| CLK | IO9 |
| DIN | IO8 |

![](media/8X16_connection_diagram.png)

#### **5. Flowchart:**

Sending one frame takes four steps: initialize the dot matrix, clear the screen, send the font bitmap, and delay. The low-level sequence of "start signal + bit-by-bit transmission" is already wrapped in the library and is not visible in the program:

![](media/matrix_flow.png)

#### **6. Test Code:**
> ⚠️ **Before uploading the code, upload the board-level library `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise `from mini_tracked_tank_robot import ...` will raise `ImportError`. Every lesson after this one uses it as well.

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

car = MiniTrackedTankRobot()
car.Matrix_init(9, 8)

# 16 bytes for 16 columns; the 8 bits of each byte are the 8 rows of one column
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])

smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

car.Matrix_clear()          # Clear the display at power-on

while True:
    car.Matrix_display(heart)
    time.sleep(3)           # Heart for 3 seconds

    car.Matrix_display(smile)
    time.sleep(2)           # Smiley for 2 seconds

    # Scroll: shift the whole image left 16 times to return to the original
    for i in range(16):
        car.Matrix_display(smile[i:] + smile[:i])
        time.sleep_ms(150)
```

#### **7. Code Explanation:**
**(1) Import the board-level library**

```python
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time
```

- The first line takes the `MiniTrackedTankRobot` class from the board-level library; the dot matrix, motors, servos, line tracking and ultrasonic drivers are all wrapped in this class.
- The file must be uploaded to the board's `lib/` directory first, otherwise the import fails.
- `time` is a standard library module and handles delays.

**(2) Create the object, init the dot matrix**

```python
car = MiniTrackedTankRobot()
car.Matrix_init(9, 8)
```

- Create a `car` object, then call `car.Matrix_init(9, 8)`: CLK on IO9, DIN on IO8.
- Internally the library configures both lines as outputs and drives them to their idle state.
- Rewired? Change these two numbers; the order is CLK first, DIN second.

**(3) Font bitmaps wrapped with `bytes()`**

```python
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
```

- 16 columns × 8 rows = 128 LEDs, so a bitmap is 16 bytes: one byte per column, its 8 bits covering that column's 8 rows with bit0 at the top.
- `0x00` means the whole column is off; `0x1C` is `0001 1100`, lighting rows 3, 4 and 5.
- `bytes([...])` instead of a plain list: `car.Matrix_display()` expects a byte string, and in MicroPython a `bytes` object uses less memory than a `list`.

**(4) Clear the screen, then loop the display**

```python
car.Matrix_clear()          # Clear the display at power-on

while True:
    car.Matrix_display(heart)
    time.sleep(3)           # Heart for 3 seconds

    car.Matrix_display(smile)
    time.sleep(2)           # Smiley for 2 seconds
```

- At power-on the display memory holds random values, so `car.Matrix_clear()` first sends 16 zeros to avoid a garbled flash on the first frame.
- `car.Matrix_display()` pushes the whole image in; `sleep(3)` / `sleep(2)` hold it for 3 s and 2 s — these delays decide the display time, sending the bitmap itself takes only about 1 ms.
- `while True` is the MicroPython main loop, equivalent to Arduino's `loop()` but without a separate function: indented lines are the loop body.

**(5) Scroll by slicing and wrapping**

```python
    for i in range(16):
        car.Matrix_display(smile[i:] + smile[:i])
        time.sleep_ms(150)
```

- `smile[i:]` takes bytes i to the end, `smile[:i]` the first i bytes; joining them shifts the image left by i columns. As i runs 0→15, a full 16-column shift restores the original with no gap at the seam.
- `bytes` supports slice-and-concatenate and the result is still `bytes`, so it feeds straight into `car.Matrix_display()`.
- `time.sleep_ms(150)` rather than `sleep(0.15)` avoids floating point and is lighter in MicroPython; 80 makes scrolling nearly twice as fast while still readable.

#### **8. Drawing Your Own Pattern: Online Font Bitmap Generator**

The 16 bytes in `heart` and `smile` are not calculated by hand; they are clicked out in an online tool. Address: [dotmatrixtool.com](http://dotmatrixtool.com/).

When it opens, there is a 16×16 grid in the middle. Below the grid are the `Generate` and `Clear` buttons, and under those a row of four drop-down boxes: `Width`, `Height`, `Byte Order`, and `Endian`.

![](media/matrix_tool_ui.png)

**Step 1: change the grid to 8 rows and 16 columns.** Select 16 for `Width` and 8 for `Height`; the grid changes from a square into a long strip, and the status text below becomes `16px by 8px, column major, little endian.`

This default of **column major + little endian** happens to be exactly the format the code needs: the 16 bytes correspond to the 16 columns in order, and bit0 of every byte is the top row. So the `Byte Order` and `Endian` boxes can be left alone.

![](media/matrix_tool_size.png)

**Step 2: left-click to light a dot, right-click to erase it.** A left click lights one cell and a wrong click is erased with the right button (or Ctrl + left click). Try clicking the 16 bytes of `smile` from the code to see whether the smiley reappears — after doing this once, you will not have to memorize the format of **one byte per column, bit0 at the top row**.

**Step 3: click Generate to get the data.** Once the drawing is done, click `Generate` and a block of `const uint8_t data[] = {...}` appears at the bottom of the page; the 16 hexadecimal bytes are inside the square brackets.

![](media/matrix_tool_gen.png)

Copy these 16 bytes into `smile = bytes([...])` in the code and run it again; the dot matrix now displays the picture you drew.

> The tool outputs C-language `const uint8_t data[]` format, which must be rewritten as `bytes([...])` in MicroPython: **copy only the 16 bytes inside the square brackets**, wrap them with `bytes([` and `])`, and keep the comma separators as they are.

#### **9. Expected Behavior:**
After power-on the dot matrix clears first, then cycles through the following rhythm:

1. The heart pattern is displayed for 3 seconds;
2. The smiley pattern is displayed for 2 seconds;
3. The smiley pattern scrolls to the left as a whole, moving one column every 150 ms; after 16 columns it returns to the original image, and then the sequence restarts from step 1.

If the heart and the smiley are clearly lit and the scrolling is continuous without missing columns, the wiring and the font bitmaps are both correct.

![](media/A1.gif)

#### **10. Troubleshooting:**

(1) After starting, the Shell below Thonny reports `ImportError: no module named 'mini_tracked_tank_robot'` and the dot matrix stays completely dark. This is most likely because the board-level library was not saved to the board. In Thonny, save `mini_tracked_tank_robot.py` to the `lib/` directory on the board and run the lesson code again.

(2) The Shell shows no error but the screen does not light up at all. First check whether CLK and DIN are swapped. In the code `car.Matrix_init(9, 8)` means CLK first and DIN second, corresponding to CLK on IO9 and DIN on IO8; if the two lines are swapped the screen stays dark, so reinsert them according to the wiring table.

(3) The screen lights up but the pattern is garbled, has missing columns, or is mirrored. The problem is usually in the font bitmap. The 16 bytes correspond to the 16 columns in order and bit0 of each byte is the top row; when using the online tool, select 16 for Width and 8 for Height, keep **column major + little endian**, and copy only the 16 bytes inside the square brackets into `bytes([...])` without changing the order.

(4) The Shell reports `NameError: name 'heart' isn't defined`, which means a font bitmap variable is used before it is defined. Check that the `heart` and `smile` `bytes` objects are defined before the loop, and that their capitalization matches how they are used in `car.Matrix_display()`.
