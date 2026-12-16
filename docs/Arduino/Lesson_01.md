### Lesson 1: Dot-Matrix Display & Scrolling Text

#### **1.1 Introduction:**

![](media/intro_01.jpg)

Want the car to talk? The secret is the 8×16 dot matrix on its face. Happy, it draws a heart; startled, it flashes an exclamation mark; when it scores, it grins so hard its eyes close. In this lesson we light that face up (Experiment 1), then turn it into a noticeboard you can push messages to from your phone (Experiment 2) — same two wires, twice the fun.

#### **1.2 Parts List:**

Parts used in this lesson:

| 8×16 LED dot matrix ×1 | Mounting acrylic for the 8×16 matrix ×1 |
| :---: | :---: |
| ![](../media/kit_06.png) | ![](../media/kit_10.png) |
| ESP32-S3 development board ×1 | DRV8835 motor expansion board ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_04.png) |
| 2.4 GHz router or phone hotspot ×1 |  |
| ![](media/wifi.png) |  |

**⚠️The dot matrix was installed in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. Experiment 2 also needs a 2.4 GHz Wi-Fi hotspot. For the complete kit, see the parts list in Section 1.4.**

#### **1.3 Experiment 1: 8×16 Dot Matrix Expression Display**



From a distance it is a picture; up close, nothing but dots. The 8×16 panel on the front of the car is how it talks to you — a heart when it sets off, an exclamation mark when something gets in its way, a smiley when it scores. Lesson 1 leaves the motors and sensors alone and simply brings that face to life.



##### **1.3.1 Expected Behavior:**


After power-on the panel clears first, then loops through the following rhythm:

1. The heart is displayed for 3 seconds;
2. The smiley is displayed for 2 seconds;
3. The smiley scrolls to the left as a whole, one column every 150 ms; after 16 columns it returns to the original picture and the sequence restarts from step 1.

If the heart and smiley light up clearly and the scrolling is continuous with no missing columns, the wiring and the font bitmaps are both correct.

![](media/A1.gif)


##### **1.3.2 Test Code:**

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


##### **1.3.3 Flowchart:**


Sending one frame takes four steps: first tell the chip **to write data**, then set the starting point at column 0, then send the 16 bytes in a row, and finally turn the display on.

![](media/matrix_flow.png)


##### **1.3.4 Code Explanation:**


**(1) Font bitmaps: one byte per column, bit0 at the top**

```cpp
// Smile font bitmap: 16 bytes for 16 columns, 8 bits per byte for 8 rows per column
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};
```

The panel has 8 rows and 16 columns (128 LEDs), so each bitmap is 16 bytes: one byte per column, with its 8 bits representing the 8 rows and bit0 at the very top. `0x00` turns a whole column off; `0x1C` (`0001 1100`) lights rows 3-5. The patterns are drawn pixel by pixel rather than computed; the online font generator is covered in Section 1.5.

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


#### **1.4 Experiment 2: Wi-Fi Dot Matrix Message Display**



![](media/intro_12.jpg)

Back in Experiment 1 the dot matrix could only loop through a few patterns baked into the code. Now turn it into a message board: connect your phone to the same Wi-Fi as the car, open the board's address in a browser, type a sentence, tap send — and the words roll across the dots.



##### **1.4.1 Expected Behavior:**


After power-on the serial port prints: `Dot matrix display ready, open on your phone: http://172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/C_12.png)

With the phone on the same Wi-Fi and that address opened in a browser, a dark page appears: an input box, a **Send to Dot Matrix** button and two lines of instructions below.

| Input | Dot matrix behavior |
| --- | --- |
| `HI` | Centered and held still |
| `LOVE` | Scrolls right to left, then leaves 16 blank columns before looping |

![](media/A12.gif)

**Screenshot of the web page:**

![](media/A12-1.jpg)


##### **1.4.2 Test Code:**

:::{admonition} Note
:class: note
**Before uploading, change one thing**: replace `WIFI_SSID` and `WIFI_PASS` at the top of the code with your own Wi-Fi name and password — otherwise it won't connect.

Two more conditions must hold at the same time: the Wi-Fi must be **2.4 GHz** (the board doesn't support 5 GHz), and the phone and the car must be on the **same LAN** — otherwise the browser can't open the board's IP.

**This project has two files**: `WiFi_DotMatrix.ino` and `webpage.h`. All the page HTML lives in `webpage.h`; the `.ino` keeps only the Arduino logic. Put both files in the same folder — if one is missing, compilation fails.
:::


```cpp
#include <WiFi.h>
#include <WebServer.h>
#include "webpage.h"  // Web page content

// ===== Wi-Fi configuration =====
// Only 2.4 GHz is supported
const char* WIFI_SSID = "Your WiFi name";
const char* WIFI_PASS = "Your WiFi password";

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connected to module CLK
#define DIN_Pin 8  // Data, connected to module DIN

// ===== Scroll parameters =====
#define SCROLL_MS 120  // Scroll interval per column (ms), smaller is faster
#define MAX_CHARS  24  // Maximum number of characters

// ===== 5×7 font bitmap =====
// 5 columns per character, 1 byte/column, bit0 is the top row, bit6 is the bottom row
// Index 0~25 for A~Z, 26~35 for 0~9, 36 for space
const uint8_t FONT[37][5] = {
  {0x7E, 0x11, 0x11, 0x11, 0x7E},  // A
  {0x7F, 0x49, 0x49, 0x49, 0x36},  // B
  {0x3E, 0x41, 0x41, 0x41, 0x22},  // C
  {0x7F, 0x41, 0x41, 0x22, 0x1C},  // D
  {0x7F, 0x49, 0x49, 0x49, 0x41},  // E
  {0x7F, 0x09, 0x09, 0x09, 0x01},  // F
  {0x3E, 0x41, 0x49, 0x49, 0x7A},  // G
  {0x7F, 0x08, 0x08, 0x08, 0x7F},  // H
  {0x00, 0x41, 0x7F, 0x41, 0x00},  // I
  {0x20, 0x40, 0x41, 0x3F, 0x01},  // J
  {0x7F, 0x08, 0x14, 0x22, 0x41},  // K
  {0x7F, 0x40, 0x40, 0x40, 0x40},  // L
  {0x7F, 0x02, 0x0C, 0x02, 0x7F},  // M
  {0x7F, 0x04, 0x08, 0x10, 0x7F},  // N
  {0x3E, 0x41, 0x41, 0x41, 0x3E},  // O
  {0x7F, 0x09, 0x09, 0x09, 0x06},  // P
  {0x3E, 0x41, 0x51, 0x21, 0x5E},  // Q
  {0x7F, 0x09, 0x19, 0x29, 0x46},  // R
  {0x46, 0x49, 0x49, 0x49, 0x31},  // S
  {0x01, 0x01, 0x7F, 0x01, 0x01},  // T
  {0x3F, 0x40, 0x40, 0x40, 0x3F},  // U
  {0x1F, 0x20, 0x40, 0x20, 0x1F},  // V
  {0x3F, 0x40, 0x38, 0x40, 0x3F},  // W
  {0x63, 0x14, 0x08, 0x14, 0x63},  // X
  {0x07, 0x08, 0x70, 0x08, 0x07},  // Y
  {0x61, 0x51, 0x49, 0x45, 0x43},  // Z
  {0x3E, 0x51, 0x49, 0x45, 0x3E},  // 0
  {0x00, 0x42, 0x7F, 0x40, 0x00},  // 1
  {0x42, 0x61, 0x51, 0x49, 0x46},  // 2
  {0x21, 0x41, 0x45, 0x4B, 0x31},  // 3
  {0x18, 0x14, 0x12, 0x7F, 0x10},  // 4
  {0x27, 0x45, 0x45, 0x45, 0x39},  // 5
  {0x3C, 0x4A, 0x49, 0x49, 0x30},  // 6
  {0x01, 0x71, 0x09, 0x05, 0x03},  // 7
  {0x36, 0x49, 0x49, 0x49, 0x36},  // 8
  {0x06, 0x49, 0x49, 0x29, 0x1E},  // 9
  {0x00, 0x00, 0x00, 0x00, 0x00}   // Space
};

WebServer server(80);      // Web server
String msg = "HELLO";      // Text to display
int scrollPos = 0;         // Current start column
unsigned long lastScrollAt = 0;
bool needRedraw = true;    // Text changed, static display needs redraw

void setup() {
  // Pull both lines high, set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  Serial.begin(115200);
  delay(300);

  // Connect to Wi-Fi
  Serial.print("Connecting ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Dot matrix display ready, open on your phone: http://");
  Serial.println(WiFi.localIP());

  // Home page
  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", index_html);
  });

  // Receive text
  server.on("/msg", []() {
    String t = server.arg("t");
    t.trim();
    t.toUpperCase();                       // Font contains uppercase only
    if (t.length() > MAX_CHARS) {
      t = t.substring(0, MAX_CHARS);       // Truncate if too long
    }
    if (t.length() > 0) {
      msg = t;
      scrollPos = 0;            // Start scrolling in from the rightmost column
      needRedraw = true;        // Mark as needing redraw
    }
    server.sendHeader("Location", "/");     // Back to home page
    server.send(302, "text/plain", "");
  });

  server.begin();
}

void loop() {
  server.handleClient();  // Handle web requests

  // ---- Fits on one screen: centered static display ----
  if (textWidth() <= 16) {
    if (needRedraw) {     // Redraw only when text changes
      renderStatic();
      needRedraw = false;
    }
    return;
  }

  // ---- Exceeds one screen: scroll horizontally ----
  if (millis() - lastScrollAt < SCROLL_MS) return;
  lastScrollAt = millis();

  renderFrame(scrollPos);
  scrollPos++;

  // After scrolling the whole text, leave 16 blank columns then loop
  int totalCols = textWidth() + 16;
  if (scrollPos >= totalCols) {
    scrollPos = 0;
  }
}

// ===== Width calculation =====
// Number of columns occupied by the whole text
// 6 columns per character, no spacing after the last character
int textWidth() {
  if (msg.length() == 0) return 0;
  return msg.length() * 6 - 1;
}

// ===== Static display =====
// Display the whole text centered within 16 columns
void renderStatic() {
  int total = textWidth();
  int startCol = (16 - total) / 2;  // Number of blank columns on the left

  uint8_t cols[16];
  for (int i = 0; i < 16; i++) {
    int idx = i - startCol;                 // Map to the column index in the whole text
    cols[i] = (idx >= 0) ? getColumn(idx) : 0;  // Fill blank before the start of the text
  }

  matrix_display(cols);
}

// ===== Render one frame =====
// Capture one screen starting from column pos of the whole text
void renderFrame(int pos) {
  uint8_t cols[16];

  for (int i = 0; i < 16; i++) {
    cols[i] = getColumn(pos + i);
  }

  matrix_display(cols);
}

// Get column idx of the whole text
uint8_t getColumn(int idx) {
  if (idx < 0) return 0;                    // Not yet on screen

  int charIdx = idx / 6;                    // Character index (6 columns per character: 5 font bitmap columns + 1 spacing column)
  int colIdx  = idx % 6;                    // Column index within the character

  if (charIdx >= (int)msg.length()) return 0;  // Beyond the end of the text
  if (colIdx >= 5) return 0;                   // Spacing column

  int fi = charToIndex(msg[charIdx]);
  return FONT[fi][colIdx];
}

// Convert character to font bitmap index
int charToIndex(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';       // A~Z → 0~25
  if (c >= '0' && c <= '9') return 26 + (c - '0'); // 0~9 → 26~35
  return 36;                                       // Treat other characters as space
}

// ===== Dot matrix driver =====
// Write 16 bytes of font bitmap to the dot matrix display buffer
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

// Start condition: falling edge of DIN while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send 1 byte, LSB first: set data while CLK is LOW, sample on rising edge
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

// Stop condition: rising edge of DIN while CLK is HIGH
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

##### **1.4.3 Flowchart:**


From tapping **Send** on the phone to seeing the message light up on the dot matrix, the signal passes through four stages:

![](media/wifi_matrix_flow.png)


##### **1.4.4 Code Explanation:**


**(1) Font: five columns per character, uppercase only**

```cpp
// ===== 5×7 font bitmap =====
// 5 columns per character, 1 byte/column, bit0 is the top row, bit6 is the bottom row
// Index 0~25 for A~Z, 26~35 for 0~9, 36 for space
const uint8_t FONT[37][5] = {
```

The first dimension indexes 37 characters (0-25 A-Z, 26-35 digits, 36 space); the second has five bytes — one byte per column, one bit per row, bit0 at the top. Eight rows cannot show the descenders of lowercase b, p and g, so the font stores uppercase, digits and space only. To add a symbol, append five bytes to `FONT` and update the index.

**(2) Four globals connect the web callback to loop()**

```cpp
WebServer server(80);      // Web server
String msg = "HELLO";      // Text to display
int scrollPos = 0;         // Current start column
unsigned long lastScrollAt = 0;
bool needRedraw = true;    // Text changed, static display needs redraw
```

The callback changes `msg`; `loop()` reads it to decide what to draw. `scrollPos` tracks the current column, `lastScrollAt` the last frame time (intervals use `millis()`, not `delay()`), and `needRedraw` says 'the text changed, redraw the static frame once'. Without that flag, a loop running thousands of times a second would redraw the same text thousands of times and slow the web server.

**(3) Clean the submitted text before storing it**

```cpp
  // Receive text
  server.on("/msg", []() {
    String t = server.arg("t");
    t.trim();
    t.toUpperCase();                       // Font contains uppercase only
    if (t.length() > MAX_CHARS) {
      t = t.substring(0, MAX_CHARS);       // Truncate if too long
    }
    if (t.length() > 0) {
      msg = t;
      scrollPos = 0;            // Start scrolling in from the rightmost column
      needRedraw = true;        // Mark as needing redraw
    }
    server.sendHeader("Location", "/");     // Back to home page
    server.send(302, "text/plain", "");
  });
```

`/msg` takes the phone's text, trims it, uppercases it (the font has no lowercase) and truncates it to `MAX_CHARS`, then resets the scroll position. A 302 redirect sends the browser back to the home page so a refresh does not resubmit the old text. The callback never draws anything — that happens in `loop()`.

**(4) If it fits, draw once and stop**

```cpp
void loop() {
  server.handleClient();  // Handle web requests

  // ---- Fits on one screen: centered static display ----
  if (textWidth() <= 16) {
    if (needRedraw) {     // Redraw only when text changes
      renderStatic();
      needRedraw = false;
    }
    return;
  }
```

`handleClient()` must run every iteration or web requests go unanswered; it only checks for requests and returns immediately otherwise. When the text fits in 16 columns it is centered and drawn only while `needRedraw` is true. The `return` matters too: a short message ends this iteration instead of falling through to the scrolling logic.

**(5) If it does not fit, scroll with timestamps**

```cpp
  // ---- Exceeds one screen: scroll horizontally ----
  if (millis() - lastScrollAt < SCROLL_MS) return;
  lastScrollAt = millis();

  renderFrame(scrollPos);
  scrollPos++;

  // After scrolling the whole text, leave 16 blank columns then loop
  int totalCols = textWidth() + 16;
  if (scrollPos >= totalCols) {
    scrollPos = 0;
  }
```

`millis() - lastScrollAt < SCROLL_MS` is the interval check — `delay(120)` would freeze the whole `loop()`, so phone submissions would wait. With timestamps the loop returns right after one frame and can serve requests next time. Each character takes 6 columns (5 glyph + 1 gap, no trailing gap), so two characters fit and three start scrolling; adding 16 blank columns gives a visible pause between laps.

**(6) getColumn() takes one column straight from the font**

```cpp
// Get column idx of the whole text
uint8_t getColumn(int idx) {
  if (idx < 0) return 0;                    // Not yet on screen

  int charIdx = idx / 6;                    // Character index (6 columns per character: 5 font bitmap columns + 1 spacing column)
  int colIdx  = idx % 6;                    // Column index within the character

  if (charIdx >= (int)msg.length()) return 0;  // Beyond the end of the text
  if (colIdx >= 5) return 0;                   // Spacing column

  int fi = charToIndex(msg[charIdx]);
  return FONT[fi][colIdx];
}
```

A frame needs only 16 columns, so there is no need to build the whole sentence in memory: divide the global index by 6 to get the character and take the remainder for the column inside it. Both operations must appear together — using only one garbles the text. Column 5 is the gap and past-the-end indices return 0 (off). `renderStatic()` and `renderFrame()` merely assemble 16 columns for `matrix_display()`, explained in Experiment 1.


#### **1.5 Font Bitmap Tool:**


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


#### **1.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Display | 8×16 LED matrix (8 rows × 16 columns) |
| Signal pins | CLK = IO9, DIN = IO8 |
| Font format | 16 bytes, one per column, bit0 at the top |
| Brightness | `0x80` off; `0x88` dimmest, `0x8F` brightest; the examples use `0x8A` |
| Character set | 5×7, 5 columns per character, 1 byte per column |
| Wi-Fi mode | STA, 2.4 GHz only |

#### **1.7 Wiring:**

The dot matrix only needs two signal lines plus power:

| Dot matrix pin | Controller GPIO |
| --- | :---: |
| CLK | IO9 |
| DIN | IO8 |

![](media/8X16_connection_diagram.png)

#### **1.8 Troubleshooting:**

##### **1.8.1 Experiment: 8×16 Dot Matrix Expression Display**

(1) The whole panel stays dark: first check whether CLK and DIN are reversed. In the code `CLK_Pin` is IO9 and `DIN_Pin` is IO8; swap the two and the panel will not light up.

(2) A scrambled pattern, missing columns, or a left-right mirror image: the byte order of the font bitmap is almost certainly wrong. The 16 bytes correspond in order to the 16 columns and bit0 of each byte is the top row; when generating with the online tool, set Width to 16 and Height to 8 and keep **column-major + little-endian**.

(3) Only the first column lights and all the rest are dark: the 16 bytes in `matrix_display()` must be sent in a single transfer (after `0xC0` and before `IIC_end()`). Insert an `IIC_start()` in the middle and the chip rewrites from column 0 every time, leaving only one column on screen.

(4) The scrolling runs backwards or looks jerky: the shift formula is `smile[(i + shift) % 16]`; to scroll the other way use `(i - shift + 16) % 16` — adding 16 first keeps the index positive, because a negative `% 16` in C++ stays negative and reads outside the array. Lower `delay(150)` for faster scrolling, but below 80 the picture starts to blur.

##### **1.8.2 Experiment: Wi-Fi Dot Matrix Message Display**

**If Wi-Fi won't connect or the page won't open, check in this order:**

(1) **Did you change the credentials?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you flash, it will never connect; replace them with your router's name and password.

(2) **Nothing at all on serial?** Press the RESET button on the board and try again — the previous sketch may be stuck.

![](media/RESET.png)

(3) **Dots keep printing on serial, no IP?** Wi-Fi connection failed. The router must be **2.4 GHz**; the board doesn't support 5 GHz. If you have no 2.4 G network, turn on a phone hotspot (hotspots default to 2.4 G).

(4) **Got an IP but the page won't open?** The address must include `http://`, and the IP must be the one printed on serial; the phone must be on the same Wi-Fi, and the first three octets of both IPs must match.

(5) **Same subnet but still won't open?** Log in to the router settings and turn off **AP isolation**; when it's enabled, devices on the same Wi-Fi can't reach one another.
