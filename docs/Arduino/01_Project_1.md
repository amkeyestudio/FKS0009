### Project 1: 8×16 Dot Matrix Expression Display

#### **1. Introduction:**

![](media/intro_01.jpg)

From a distance it is a picture; up close, nothing but dots. The 8×16 panel on the front of the car is how it talks to you — a heart when it sets off, an exclamation mark when something gets in its way, a smiley when it scores. Lesson 1 leaves the motors and sensors alone and simply brings that face to life.


#### **2. Parts List:**
The parts used in this lesson:

| 8×16 LED dot matrix display ×1 | 8×16 bent acrylic mounting plate for the dot matrix ×1 |
| :---: | :---: |
| ![](../media/kit_06.png) | ![](../media/kit_10.png) |
| ESP32-S3 development board ×1 | DRV8835 motor expansion board ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_04.png) |
> ⚠️ **The dot matrix was already installed in Chapter 2. This table is for reference only — nothing needs to be removed; the wiring notes below merely show how the connections are made, again for reference, so no assembly or disassembly is required. For the complete parts list, see the kit list in Section 1.4.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Display spec | 8×16 LED dot matrix (8 rows × 16 columns) |
| Signal pins | CLK = IO9, DIN = IO8 |
| Font bitmap format | 16 bytes, one byte for the 8 rows of one column, bit0 at the top row |
| Brightness control | `0x80` turns the display off; `0x88` is dimmest, `0x8F` brightest; the example uses `0x8A` |
| Display sequence | Heart 3 s → smiley 2 s → scrolling smiley (150 ms per frame) |

#### **4. Wiring:**

The dot matrix only needs two signal lines plus power:

| Dot matrix pin | Controller GPIO |
| --- | :---: |
| CLK | IO9 |
| DIN | IO8 |

![](media/8X16_connection_diagram.png)

#### **5. Flowchart:**

Sending one frame takes four steps: first tell the chip **to write data**, then set the starting point at column 0, then send the 16 bytes in a row, and finally turn the display on.

![](media/matrix_flow.png)

#### **6. Test Code:**
```cpp
// Dot matrix display signal lines (see wiring table)
#define CLK_Pin 9   // Clock, connect to module CLK
#define DIN_Pin 8   // Data, connect to module DIN

// Smile font bitmap: 16 bytes for 16 columns, 8 bits per byte for 8 rows per column
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Heart font bitmap, same format as smile
unsigned char heart[] = {
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
    0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
};

void setup() {
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  
  // Pull both lines high to leave the bus idle
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  
  // Clear display on power on to avoid residue
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);
}

void loop() {
  // Show heart for 3 s
  matrix_display(heart);
  delay(3000);
  
  // Show smile for 2 s
  matrix_display(smile);
  delay(2000);
  
  // Scroll: shift the font bitmap left by 1 column
  for (int shift = 0; shift < 16; shift++) {
    unsigned char scroll_data[16];
    for (int i = 0; i < 16; i++) {
      // Wrap around the bitmap; after 16 columns it returns to the original
      scroll_data[i] = smile[(i + shift) % 16]; 
    }
    matrix_display(scroll_data);
    delay(150); // Scroll interval, smaller is faster
  }
}

// Write the 16-byte font bitmap to the dot matrix display buffer
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();
  
  // 0xC0: display buffer start address 0
  IIC_start();
  IIC_send(0xC0);
  
  // Write 16 columns consecutively
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  // 0x8A: display on (0x88 dimmest, 0x8F brightest)
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Start condition: DIN falling edge while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send 1 byte, LSB first: set data when CLK is LOW, sample on rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock low, prepare data
    delayMicroseconds(3);
    
    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);
    
    digitalWrite(CLK_Pin, HIGH); // Pull clock high, module samples
    delayMicroseconds(3);
    
    send_data = send_data >> 1;  // Shift right to get the next bit
  }
}

// Stop condition: DIN rising edge while CLK is HIGH
void IIC_end() {
  digitalWrite(CLK_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
}
```

#### **7. Code Explanation:**

**(1) Two signal lines, no hardware I2C**

```cpp
#define CLK_Pin 9   // Clock, connect to module CLK
#define DIN_Pin 8   // Data, connect to module DIN
```

- The dot matrix uses two ordinary IO pins, not hardware I2C: CLK is the clock, DIN is the data.
- The three functions below flip these two lines with `digitalWrite()` to generate the timing the panel recognizes — software-simulated I2C.

**(2) Two font bitmaps, 16 bytes each**

```cpp
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};
```

- 16 columns × 8 rows = 128 LEDs, so the bitmap is 16 bytes: one byte per column, its 8 bits the 8 rows, with bit0 at the very top.
- `0x00` turns a whole column off; `0x1C` is `0001 1100`, lighting rows 3, 4 and 5. Both pictures are drawn bit by bit like this, not calculated.

**(3) setup: pull both lines high, then clear the screen**

```cpp
void setup() {
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  
  // Pull both lines high to leave the bus idle
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  
  // Clear display on power on to avoid residue
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);
}
```

- Right after `pinMode`, pull both lines high: CLK high + DIN high is the bus idle state, giving the start condition that follows a clear contrast.
- The display buffer holds random values at power-on, so send 16 zeroes first to avoid a flash of garbage before the first frame.

**(4) First two phases: heart 3 s, smiley 2 s**

```cpp
void loop() {
  // Show heart for 3 s
  matrix_display(heart);
  delay(3000);
  
  // Show smile for 2 s
  matrix_display(smile);
  delay(2000);
```

- `matrix_display()` takes only about 1 ms to send a whole picture; the `delay()` that follows decides how long it stays. During these two phases the controller can do nothing but wait — Lesson 15 rewrites this with `millis()` timing.
- With the scrolling, one round of `loop()` takes about 3 + 2 + 2.4 ≈ 7.4 seconds.

**(5) Scrolling: wrap-around with the modulo operator**

```cpp
  for (int shift = 0; shift < 16; shift++) {
    unsigned char scroll_data[16];
    for (int i = 0; i < 16; i++) {
      // Wrap around the bitmap; after 16 columns it returns to the original
      scroll_data[i] = smile[(i + shift) % 16]; 
    }
    matrix_display(scroll_data);
    delay(150); // Scroll interval, smaller is faster
  }
```

- Putting column `i + shift` of `smile` into column `i` shifts the picture left by `shift` columns; `% 16` wraps the index back to 0 once it passes 15, so it scrolls end to end with no black gap. `shift` runs 0 to 15, and after 16 columns the picture is back where it started.
- 16 steps × `delay(150)` = 2.4 s for one full cycle. Change 150 to 80 and the speed nearly doubles while the picture stays clear — the safest tweak. Change `% 16` to `% 17` and you read past the 16-element `smile[]` into memory outside the array: garbage on screen.

**(6) `IIC_start()` / `IIC_end()`: the start and stop markers**

```cpp
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}
```

- Start = DIN goes HIGH→LOW while CLK stays HIGH; stop = DIN goes LOW→HIGH while CLK is HIGH. Seeing these two transitions tells the chip where a command begins and ends.
- The `delayMicroseconds(3)` gaps give the chip its setup and hold time. Leave them out and short wires may still work, but as wires get longer bytes start going missing and the screen shows garbage.

**(7) `IIC_send()`: least significant bit first**

```cpp
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock low, prepare data
    delayMicroseconds(3);
    
    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);
    
    digitalWrite(CLK_Pin, HIGH); // Pull clock high, module samples
    delayMicroseconds(3);
    
    send_data = send_data >> 1;  // Shift right to get the next bit
  }
}
```

- The loop runs eight rounds: each pulls CLK low, sets the current bit on DIN, then pulls CLK high — the chip samples on the rising edge.
- `send_data & 0x01` picks out the lowest bit and `send_data >> 1` shifts right, so bits are sent **least significant first**. That order cannot be swapped: sending the most significant bit first inverts every bit of the received byte and leaves garbage on screen.

**(8) `matrix_display()`: four commands write one frame**

```cpp
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();
  
  // 0xC0: display buffer start address 0
  IIC_start();
  IIC_send(0xC0);
  
  // Write 16 columns consecutively
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  // 0x8A: display on (0x88 dimmest, 0x8F brightest)
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}
```

- Three start-send-stop sequences are three commands: `0x40` switches to write-data mode with auto-increment address, `0xC0` positions the write pointer at column 0 of the display buffer, and `0x8A` turns the display on and sets brightness (`0x88` dimmest, `0x8F` brightest).
- The 16 bytes in the middle are **sent in the same transfer as `0xC0`, with no new start in between** — the auto-increment address from `0x40` drops them into the 16 columns. Call `IIC_start()` before every byte and only the first column lights.
- One frame is 19 bytes (1 + 1 + 16 + 1) = 152 clock ticks; each bit takes three ~3 µs steps, about 9 µs, so one frame is about 1.4 ms — far below the eye's 40 ms resolution, which is why the whole panel appears lit at once.
- `0x8A` → `0x8F` is noticeably brighter but draws more current; `0x88` is the dimmest, comfortable to look at at night.

#### **8.Drawing your own pattern: an online font bitmap tool**

- The 16 bytes in `heart[]` and `smile[]` were not calculated — they were clicked together in an online tool at [dotmatrixtool.com](http://dotmatrixtool.com/).
- The middle is a 16×16 grid; under it are the `Generate` and `Clear` buttons, then a row of four drop-down boxes: `Width`, `Height`, `Byte Order` and `Endian`.

![](media/matrix_tool_ui.png)
- **Step 1: change the grid to 8 rows by 16 columns.** Set `Width` to 16 and `Height` to 8; the grid turns from a square into a wide strip and the status line below reads `16px by 8px, column major, little endian.`.
- The default **column-major + little-endian** layout is exactly the format the code wants: the 16 bytes correspond in order to the 16 columns, and bit0 of each byte is the top row. Leave `Byte Order` and `Endian` untouched.

![](media/matrix_tool_size.png)
- **Step 2: left-click to light a cell, right-click to erase it.** Each left-click lights one cell; a right-click (or Ctrl + left-click) erases a wrong one. Try copying the 16 bytes of `smile[]` from the code first and see whether the smiley reappears — then **one byte per column with bit0 at the top** needs no memorizing.
- **Step 3: click `Generate` to get the data.** A block of `const uint8_t data[] = {...}` appears at the bottom of the page, with the 16 hexadecimal bytes inside the brackets.
- Copy those 16 bytes into `smile[]` in the code, compile and upload again, and the dot matrix will show your drawing.

![](media/matrix_tool_gen.png)
Two spots that commonly trip people up:
- The tool provides `const uint8_t` while this lesson's code uses `unsigned char`. On the ESP32 the two are equivalent, so **change only the contents of the array** — the type and the array name need no change.
- Don't drop the semicolon at the end of the array; without it the compile fails immediately.

> The output generated in the third figure is exactly where `smile[]` in the code came from — use it to check your answer.

#### **9. Expected Behavior:**

After power-on the panel clears first, then loops through the following rhythm:

1. The heart is displayed for 3 seconds;
2. The smiley is displayed for 2 seconds;
3. The smiley scrolls to the left as a whole, one column every 150 ms; after 16 columns it returns to the original picture and the sequence restarts from step 1.

If the heart and smiley light up clearly and the scrolling is continuous with no missing columns, the wiring and the font bitmaps are both correct.

![](media/A1.gif)

#### **10. Troubleshooting:**

(1) The whole panel stays dark: first check whether CLK and DIN are reversed. In the code `CLK_Pin` is IO9 and `DIN_Pin` is IO8; swap the two and the panel will not light up.

(2) A scrambled pattern, missing columns, or a left-right mirror image: the byte order of the font bitmap is almost certainly wrong. The 16 bytes correspond in order to the 16 columns and bit0 of each byte is the top row; when generating with the online tool, set Width to 16 and Height to 8 and keep **column-major + little-endian**.

(3) Only the first column lights and all the rest are dark: the 16 bytes in `matrix_display()` must be sent in a single transfer (after `0xC0` and before `IIC_end()`). Insert an `IIC_start()` in the middle and the chip rewrites from column 0 every time, leaving only one column on screen.

(4) The scrolling runs backwards or looks jerky: the shift formula is `smile[(i + shift) % 16]`; change `+` to `-` to scroll the other way. Lower `delay(150)` for faster scrolling, but below 80 the picture starts to blur.
