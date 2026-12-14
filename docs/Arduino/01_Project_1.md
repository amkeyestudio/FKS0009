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

**⚠️The dot matrix was already installed in Chapter 2. This table is for reference only — nothing needs to be removed; the wiring notes below merely show how the connections are made, again for reference, so no assembly or disassembly is required. For the complete parts list, see the kit list in Section 1.4.**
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

#### **7. Expected Behavior:**

After power-on the panel clears first, then loops through the following rhythm:

1. The heart is displayed for 3 seconds;
2. The smiley is displayed for 2 seconds;
3. The smiley scrolls to the left as a whole, one column every 150 ms; after 16 columns it returns to the original picture and the sequence restarts from step 1.

If the heart and smiley light up clearly and the scrolling is continuous with no missing columns, the wiring and the font bitmaps are both correct.

![](media/A1.gif)

#### **8. Code Explanation:**

**(1) Font bitmaps: one byte per column, bit0 at the top**

```cpp
// Smile font bitmap: 16 bytes for 16 columns, 8 bits per byte for 8 rows per column
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};
```

The panel has 8 rows and 16 columns (128 LEDs), so each bitmap is 16 bytes: one byte per column, with its 8 bits representing the 8 rows and bit0 at the very top. `0x00` turns a whole column off; `0x1C` (`0001 1100`) lights rows 3-5. The patterns are drawn pixel by pixel rather than computed; the online generator is covered in section 8.

**(2) Scrolling: wrap the index around**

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

Putting `smile[i + shift]` into column `i` shifts the picture left by `shift` columns; `% 16` wraps indices past 15 back to 0, so the picture joins seamlessly at the edges. Sixteen shifts of 150 ms make a 2.4 s loop. Never change `% 16` to `% 17`: `smile[]` has only 16 elements, so you would read past the array and get garbage on the screen.

**(3) IIC_start()/IIC_end(): the start and stop markers**

```cpp
// Start condition: DIN falling edge while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}
```

A start condition is DIN going high-to-low while CLK stays high; a stop condition is the reverse. The chip uses these edges to know where a command begins and ends. `delayMicroseconds(3)` gives it setup and hold time — short wires may work without it, but longer wires drop bytes and garble the display. `setup()` leaves both lines high so the bus is idle and those transitions have a clear reference.

**(4) IIC_send(): least-significant bit first, sampled on the rising edge**

```cpp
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
```

The code puts the current bit on DIN while CLK is low, then raises CLK and the chip samples it. `& 0x01` takes the lowest bit and `>> 1` shifts for the next one, so bits go out least-significant first. Reverse the order and every byte arrives bit-reversed, showing garbage on the panel.

**(5) matrix_display(): three commands write one frame**

```cpp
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
```

Three start/send/stop groups are three commands: `0x40` selects data-write mode with auto-increment, `0xC0` sets the write pointer to column 0, and `0x8A` turns the display on with a brightness level. The 16 bytes must follow `0xC0` in one continuous transfer; inserting another `IIC_start()` midway leaves only the first column lit. One frame is 19 bytes (about 1.4 ms), far below the eye's resolution, so the whole panel appears to light at once. `setup()` sends 16 zeros first to clear random power-on contents.

#### **9.Drawing your own pattern: an online font bitmap tool**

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

#### **10. Troubleshooting:**

(1) The whole panel stays dark: first check whether CLK and DIN are reversed. In the code `CLK_Pin` is IO9 and `DIN_Pin` is IO8; swap the two and the panel will not light up.

(2) A scrambled pattern, missing columns, or a left-right mirror image: the byte order of the font bitmap is almost certainly wrong. The 16 bytes correspond in order to the 16 columns and bit0 of each byte is the top row; when generating with the online tool, set Width to 16 and Height to 8 and keep **column-major + little-endian**.

(3) Only the first column lights and all the rest are dark: the 16 bytes in `matrix_display()` must be sent in a single transfer (after `0xC0` and before `IIC_end()`). Insert an `IIC_start()` in the middle and the chip rewrites from column 0 every time, leaving only one column on screen.

(4) The scrolling runs backwards or looks jerky: the shift formula is `smile[(i + shift) % 16]`; change `+` to `-` to scroll the other way. Lower `delay(150)` for faster scrolling, but below 80 the picture starts to blur.
