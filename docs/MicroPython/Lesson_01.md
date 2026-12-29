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

From a distance it is a picture; up close it is nothing but dots. The 8×16 screen on the front of the car is how it speaks: a heart while it drives, an exclamation mark when it finds an obstacle, a smiley when it scores. In this MicroPython version the board-level library already wraps the driver, so your program only hands over the content — first, light up that face.

##### **1.3.1 Expected Behavior:**

After power-on the dot matrix clears first, then cycles through the following rhythm:

1. The heart pattern is displayed for 3 seconds;
2. The smiley pattern is displayed for 2 seconds;
3. The smiley pattern scrolls to the left as a whole, moving one column every 150 ms; after 16 columns it returns to the original image, and then the sequence restarts from step 1.

If the heart and the smiley are clearly lit and the scrolling is continuous without missing columns, the wiring and the font bitmaps are both correct.

![](media/A1.gif)

##### **1.3.2 Test Code:**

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

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload the board-level library `mini_tracked_tank_robot.py` to the `lib/` directory on the board** (see Section 5.5), otherwise `from mini_tracked_tank_robot import ...` will raise `ImportError`. Every lesson after this one uses it as well.
:::

##### **1.3.3 Flowchart:**

Sending one frame takes four steps: initialize the dot matrix, clear the screen, send the font bitmap, and delay. The low-level sequence of "start signal + bit-by-bit transmission" is already wrapped in the library and is not visible in the program:

![](media/matrix_flow.png)

##### **1.3.4 Code Explanation:**

**(1) bytes() stores the bitmap**

```python
# 16 bytes for 16 columns; the 8 bits of each byte are the 8 rows of one column
heart = bytes([
    0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
    0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
])
```

The panel is 8 rows by 16 columns (128 LEDs), so a bitmap is 16 bytes: one byte per column, with bit0 at the top of that column. `0x00` blanks a column; `0x1C` lights rows 3-5. `bytes([...])` is used instead of a plain list because `car.Matrix_display()` expects a byte string and `bytes` uses less memory.

**(2) Clear, then loop**

```python
car.Matrix_clear()          # Clear the display at power-on

while True:
    car.Matrix_display(heart)
    time.sleep(3)           # Heart for 3 seconds

    car.Matrix_display(smile)
    time.sleep(2)           # Smiley for 2 seconds
```

Power-on display memory is random, so `car.Matrix_clear()` sends 16 zeros first to avoid a garbled first frame. `time.sleep()` decides how long an image stays — sending the bitmap takes about 1 ms. `while True` is the MicroPython main loop, the equivalent of Arduino's `loop()`, and everything indented inside it is the loop body.

**(3) Scroll by slicing and wrapping**

```python
    # Scroll: shift the whole image left 16 times to return to the original
    for i in range(16):
        car.Matrix_display(smile[i:] + smile[:i])
        time.sleep_ms(150)
```

`smile[i:]` takes from byte i to the end and `smile[:i]` takes the first i bytes; concatenated, they shift the picture left by i columns. i runs 0 to 15, so after 16 steps the image wraps to itself with no gap. Slices of `bytes` are still `bytes`, so the result can go straight to `Matrix_display()`. Use `time.sleep_ms(150)` rather than `sleep(0.15)` — the millisecond version avoids floating point and saves resources.

#### **1.4 Experiment 2: Wi-Fi Dot Matrix Message Display**

![](media/intro_12.jpg)

The dot matrix from Experiment 1 could only loop a few hard-coded patterns; now it becomes a message board: your phone joins the same Wi-Fi as the car, you open the board's address in a browser, type a message, tap send, and it scrolls across the dots.

##### **1.4.1 Expected Behavior:**

After power-on the Shell prints: `Marquee display ready, open on your phone: http://172.20.10.4` (the actual IP is whatever is printed)

With the car and the phone on the same Wi-Fi, enter that IP address in the phone browser to open the control page.

![](media/P_12.png)

Join the same Wi-Fi on your phone and enter that address in a browser: a dark page appears with an input box, a **Send to matrix** button and two lines of explanation below.

| Input | dot matrix behavior |
| --- | --- |
| `HI` | Centered and static |
| `LOVE` | Scrolls from right to left, leaves 16 blank columns, then repeats |

![](media/A12.gif)

**Screenshot of the web page:**

![](media/A12-1.jpg)

##### **1.4.2 Test Code:**

```python
import network
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from mini_tracked_tank_robot_web import WebServer

WIFI_SSID = 'your_wifi_ssid'
WIFI_PASS = 'your_wifi_password'

CLK_PIN = 9
DIN_PIN = 8
SCROLL_MS = 120            # Interval between column shifts (ms), smaller is faster
MAX_CHARS = 24             # Maximum number of characters

# Dot matrix column order: this module uses the normal order (address 0 is leftmost), no flip needed
# For a module with the reversed column order (text appears mirrored), set this to True
MIRROR_X = False

# 5x7 font: 5 columns per character, one byte per column, bit0 is the top row
# Index 0-25 are A-Z, 26-35 are 0-9, 36 is the space
FONT = [
    (0x7E, 0x11, 0x11, 0x11, 0x7E),  # A
    (0x7F, 0x49, 0x49, 0x49, 0x36),  # B
    (0x3E, 0x41, 0x41, 0x41, 0x22),  # C
    (0x7F, 0x41, 0x41, 0x22, 0x1C),  # D
    (0x7F, 0x49, 0x49, 0x49, 0x41),  # E
    (0x7F, 0x09, 0x09, 0x09, 0x01),  # F
    (0x3E, 0x41, 0x49, 0x49, 0x7A),  # G
    (0x7F, 0x08, 0x08, 0x08, 0x7F),  # H
    (0x00, 0x41, 0x7F, 0x41, 0x00),  # I
    (0x20, 0x40, 0x41, 0x3F, 0x01),  # J
    (0x7F, 0x08, 0x14, 0x22, 0x41),  # K
    (0x7F, 0x40, 0x40, 0x40, 0x40),  # L
    (0x7F, 0x02, 0x0C, 0x02, 0x7F),  # M
    (0x7F, 0x04, 0x08, 0x10, 0x7F),  # N
    (0x3E, 0x41, 0x41, 0x41, 0x3E),  # O
    (0x7F, 0x09, 0x09, 0x09, 0x06),  # P
    (0x3E, 0x41, 0x51, 0x21, 0x5E),  # Q
    (0x7F, 0x09, 0x19, 0x29, 0x46),  # R
    (0x46, 0x49, 0x49, 0x49, 0x31),  # S
    (0x01, 0x01, 0x7F, 0x01, 0x01),  # T
    (0x3F, 0x40, 0x40, 0x40, 0x3F),  # U
    (0x1F, 0x20, 0x40, 0x20, 0x1F),  # V
    (0x3F, 0x40, 0x38, 0x40, 0x3F),  # W
    (0x63, 0x14, 0x08, 0x14, 0x63),  # X
    (0x07, 0x08, 0x70, 0x08, 0x07),  # Y
    (0x61, 0x51, 0x49, 0x45, 0x43),  # Z
    (0x3E, 0x51, 0x49, 0x45, 0x3E),  # 0
    (0x00, 0x42, 0x7F, 0x40, 0x00),  # 1
    (0x42, 0x61, 0x51, 0x49, 0x46),  # 2
    (0x21, 0x41, 0x45, 0x4B, 0x31),  # 3
    (0x18, 0x14, 0x12, 0x7F, 0x10),  # 4
    (0x27, 0x45, 0x45, 0x45, 0x39),  # 5
    (0x3C, 0x4A, 0x49, 0x49, 0x30),  # 6
    (0x01, 0x71, 0x09, 0x05, 0x03),  # 7
    (0x36, 0x49, 0x49, 0x49, 0x36),  # 8
    (0x06, 0x49, 0x49, 0x29, 0x1E),  # 9
    (0x00, 0x00, 0x00, 0x00, 0x00),  # Space
]

INDEX_HTML = """<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Dot Matrix Marquee</title>
<style>
body{font-family:-apple-system,"Microsoft YaHei",sans-serif;background:#1a1a1a;color:#ddd;
     text-align:center;margin:0;padding:20px}
.card{background:#242424;border-radius:14px;padding:18px;max-width:420px;margin:0 auto}
h2{margin:0 0 14px;font-size:18px;color:#4dd0e1;font-weight:500}
input{width:100%;box-sizing:border-box;height:52px;font-size:20px;text-align:center;
      border:none;border-radius:10px;background:#111;color:#eee;outline:none;
      letter-spacing:2px;text-transform:uppercase}
button{margin-top:12px;width:100%;height:52px;font-size:19px;border:none;border-radius:10px;
       background:#00897b;color:#fff}
p{font-size:13px;color:#777;margin:14px 0 0;line-height:1.6}
</style></head><body>
<div class="card">
<h2>Dot Matrix Marquee</h2>
<input id="t" maxlength="24" placeholder="Enter letters or digits">
<button onclick="send()">Send to the matrix</button>
<p id="r">Letters, digits and spaces only, up to 24 characters</p>
</div>
<script>
function send(){
  var t=document.getElementById('t').value;
  fetch('/msg?t='+encodeURIComponent(t)).then(function(){
    document.getElementById('r').innerText='Sent: '+t.toUpperCase();
  });
}
</script>
</body></html>"""

car = MiniTrackedTankRobot()
car.Matrix_init(CLK_PIN, DIN_PIN)
car.Matrix_clear()

msg = 'HELLO'
scroll_pos = 0
last_scroll = 0
need_redraw = True


def text_width(text):
    # 6 columns per character, no trailing gap after the last one
    if len(text) == 0:
        return 0
    return len(text) * 6 - 1


def char_index(c):
    if 'A' <= c <= 'Z':
        return ord(c) - ord('A')
    if '0' <= c <= '9':
        return 26 + ord(c) - ord('0')
    return 36


def get_column(idx):
    if idx < 0:
        return 0
    char_idx = idx // 6
    col_idx = idx % 6
    if char_idx >= len(msg):
        return 0
    if col_idx >= 5:
        return 0
    return FONT[char_index(msg[char_idx])][col_idx]


def send_frame(cols):
    # Reverse the 16 columns only when MIRROR_X is True (module with the reversed column order)
    if MIRROR_X:
        cols = bytes(reversed(cols))
    car.Matrix_display(bytes(cols))


def render_static():
    # Center the whole text within one 16-column screen
    total = text_width(msg)
    start_col = (16 - total) // 2
    cols = bytearray(16)
    for i in range(16):
        idx = i - start_col
        cols[i] = get_column(idx) if idx >= 0 else 0
    send_frame(cols)


def render_frame(pos):
    cols = bytearray(16)
    for i in range(16):
        cols[i] = get_column(pos + i)
    send_frame(cols)


def on_index(params):
    return INDEX_HTML


def on_msg(params):
    global msg, scroll_pos, need_redraw
    text = params.get('t', '').strip().upper()
    # Same as charToIndex in the Arduino version: invalid characters become spaces instead of being dropped
    text = ''.join(c if (('A' <= c <= 'Z') or ('0' <= c <= '9')) else ' ' for c in text)
    if len(text) > MAX_CHARS:
        text = text[:MAX_CHARS]
    if len(text) > 0:
        msg = text
        scroll_pos = 0
        need_redraw = True
    return 'OK'


# ==================== Connect to Wi-Fi ====================
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
print('Connecting to', WIFI_SSID)
wlan.connect(WIFI_SSID, WIFI_PASS)
while not wlan.isconnected():
    time.sleep(0.5)
    print('.', end='')
print()
print('Marquee display ready, open on your phone: http://' + wlan.ifconfig()[0])

server = WebServer(80)
server.route('/', on_index)
server.route('/msg', on_msg)

# ==================== Main loop ====================
while True:
    server.handle()

    # Fits on one screen: show it centered and static
    if text_width(msg) <= 16:
        if need_redraw:
            render_static()
            need_redraw = False
        time.sleep_ms(20)
        continue

    # Wider than one screen: scroll horizontally
    if time.ticks_diff(time.ticks_ms(), last_scroll) < SCROLL_MS:
        time.sleep_ms(5)
        continue

    last_scroll = time.ticks_ms()
    render_frame(scroll_pos)
    scroll_pos = (scroll_pos + 1) % (text_width(msg) + 16)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **1.4.3 Flowchart:**

From tapping **send** on the phone to lighting up the matrix, the message has to pass four stages:

![](media/wifi_matrix_flow.png)

##### **1.4.4 Code Explanation:**

**(1) Take one column from a long ribbon of text**

```python
def text_width(text):
    # 6 columns per character, no trailing gap after the last one
    if len(text) == 0:
        return 0
    return len(text) * 6 - 1


def char_index(c):
    if 'A' <= c <= 'Z':
        return ord(c) - ord('A')
    if '0' <= c <= '9':
        return 26 + ord(c) - ord('0')
    return 36


def get_column(idx):
    if idx < 0:
        return 0
    char_idx = idx // 6
    col_idx = idx % 6
    if char_idx >= len(msg):
        return 0
    if col_idx >= 5:
        return 0
    return FONT[char_index(msg[char_idx])][col_idx]
```

Every character occupies 6 columns: 5 of glyph plus 1 gap. `get_column(idx)` divides by 6 to find the character and takes the remainder for the column inside it — both operations must appear together or the text garbles. Indices past the end or in the gap return 0 (off). Scrolling only changes where the window starts; the glyphs themselves never move. `char_index()` uses the continuity of `ord` to map letters and digits to font indices; unknown characters map to index 36, the space.

**(2) Two renderers and column-order mirroring**

```python
def send_frame(cols):
    # Reverse the 16 columns only when MIRROR_X is True (module with the reversed column order)
    if MIRROR_X:
        cols = bytes(reversed(cols))
    car.Matrix_display(bytes(cols))


def render_static():
    # Center the whole text within one 16-column screen
    total = text_width(msg)
    start_col = (16 - total) // 2
    cols = bytearray(16)
    for i in range(16):
        idx = i - start_col
        cols[i] = get_column(idx) if idx >= 0 else 0
    send_frame(cols)


def render_frame(pos):
    cols = bytearray(16)
    for i in range(16):
        cols[i] = get_column(pos + i)
    send_frame(cols)
```

Each frame starts with a 16-element `bytearray`. `render_static()` computes a centered start column so a short message sits in the middle; `render_frame(pos)` takes 16 consecutive columns from `pos`, and incrementing `pos` shifts the picture left by one. If a replacement panel has the opposite column order, set `MIRROR_X = True` and `send_frame()` reverses the 16 columns. Finally everything becomes `bytes` for `Matrix_display()`.

**(3) The page only delivers text**

```python
def on_index(params):
    return INDEX_HTML


def on_msg(params):
    global msg, scroll_pos, need_redraw
    text = params.get('t', '').strip().upper()
    # Same as charToIndex in the Arduino version: invalid characters become spaces instead of being dropped
    text = ''.join(c if (('A' <= c <= 'Z') or ('0' <= c <= '9')) else ' ' for c in text)
    if len(text) > MAX_CHARS:
        text = text[:MAX_CHARS]
    if len(text) > 0:
        msg = text
        scroll_pos = 0
        need_redraw = True
    return 'OK'
```

`route()` binds a URL to a function whose return value goes straight to the browser: `/` serves the HTML, `/msg?t=...` calls `on_msg()`. `params` is the parsed argument dictionary. The received text is trimmed, uppercased (the font has no lowercase), and **non-alphanumeric characters are replaced with spaces rather than deleted** so character positions do not shift; it is then truncated to 24. The callback updates `msg`, resets scrolling and sets the redraw flag, but never draws anything itself.

**(4) Connect to Wi-Fi and register routes**

```python
# ==================== Connect to Wi-Fi ====================
wlan = network.WLAN(network.STA_IF)
wlan.active(True)
print('Connecting to', WIFI_SSID)
wlan.connect(WIFI_SSID, WIFI_PASS)
while not wlan.isconnected():
    time.sleep(0.5)
    print('.', end='')
print()
print('Marquee display ready, open on your phone: http://' + wlan.ifconfig()[0])

server = WebServer(80)
server.route('/', on_index)
server.route('/msg', on_msg)
```

`STA_IF` makes the board a client like a phone; it stays in the `while` loop printing a dot every half second until `isconnected()` is true. The address to type in a browser is `ifconfig()[0]`, printed at startup and different each power-on. `WebServer(80)` listens on the default HTTP port; two `route()` calls bind the home page and the submit endpoint. Add more endpoints in the same way.

**(5) Web first, non-blocking timing**

```python
# ==================== Main loop ====================
while True:
    server.handle()

    # Fits on one screen: show it centered and static
    if text_width(msg) <= 16:
        if need_redraw:
            render_static()
            need_redraw = False
        time.sleep_ms(20)
        continue

    # Wider than one screen: scroll horizontally
    if time.ticks_diff(time.ticks_ms(), last_scroll) < SCROLL_MS:
        time.sleep_ms(5)
        continue

    last_scroll = time.ticks_ms()
    render_frame(scroll_pos)
    scroll_pos = (scroll_pos + 1) % (text_width(msg) + 16)
```

Every iteration starts with `server.handle()` or requests go unanswered. If the message fits in 16 columns it is drawn once under `need_redraw`, then the flag is cleared. Otherwise `ticks_diff()` provides a non-blocking interval — using `sleep(120)` would freeze the loop so phone submissions wait. The `+16` in the modulo gives a blank-panel pause between laps so the first and last characters do not stick together.

#### **1.5 Font Bitmap Tool:**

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

#### **1.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Display | 8×16 dot matrix (8 rows × 16 columns) |
| Signal pins | CLK = IO9, DIN = IO8 |
| Font format | 16 bytes, one per column, bit0 at the top |
| Brightness | `0x80` off; `0x88` dimmest, `0x8F` brightest; the examples use `0x8A` |
| Character set | 5×7, 5 columns per character, 1 byte per column |
| Wi-Fi mode | STA, 2.4 GHz only |

#### **1.7 Wiring:**

The dot matrix needs only two signal lines plus power:

| dot matrix pin | Development board GPIO |
| --- | :---: |
| CLK | IO9 |
| DIN | IO8 |

![](media/8X16_connection_diagram.png)

#### **1.8 Troubleshooting:**

##### **1.8.1 Experiment: 8×16 Dot Matrix Expression Display**

(1) After starting, the Shell below Thonny reports `ImportError: no module named 'mini_tracked_tank_robot'` and the dot matrix stays completely dark. This is most likely because the board-level library was not saved to the board. In Thonny, save `mini_tracked_tank_robot.py` to the `lib/` directory on the board and run the lesson code again.

(2) The Shell shows no error but the screen does not light up at all. First check whether CLK and DIN are swapped. In the code `car.Matrix_init(9, 8)` means CLK first and DIN second, corresponding to CLK on IO9 and DIN on IO8; if the two lines are swapped the screen stays dark, so reinsert them according to the wiring table.

(3) The screen lights up but the pattern is garbled, has missing columns, or is mirrored. The problem is usually in the font bitmap. The 16 bytes correspond to the 16 columns in order and bit0 of each byte is the top row; when using the online tool, select 16 for Width and 8 for Height, keep **column major + little endian**, and copy only the 16 bytes inside the square brackets into `bytes([...])` without changing the order.

(4) The Shell reports `NameError: name 'heart' isn't defined`, which means a font bitmap variable is used before it is defined. Check that the `heart` and `smile` `bytes` objects are defined before the loop, and that their capitalization matches how they are used in `car.Matrix_display()`.

##### **1.8.2 Experiment: Wi-Fi Dot Matrix Message Display**

**If the Wi-Fi will not connect or the page will not open, check in this order:**

(1) **Have the credentials been changed?** If `WIFI_SSID` and `WIFI_PASS` at the top of the code are still placeholders when you run it, it will certainly not connect; change them to your own router's name and password.

(2) **Nothing at all in the Shell.** Press the RESET button on the board and try again; the previous program may be stuck.

![](media/RESET.png)

(3) **The Shell keeps printing dots and never gets an IP.** The Wi-Fi connection failed. The router must be **2.4 GHz**; the board does not support 5 GHz, and if you have no 2.4 GHz network, turn on your phone's hotspot (hotspots default to 2.4 GHz).

(4) **An IP appears but the page will not open.** The address needs `http://`, and the IP must be the one the Shell printed; the phone has to be on the same Wi-Fi, and the first three parts of both IPs must match.

(5) **Same subnet, still will not open.** Go into the router settings and turn off **AP isolation**; with it on, devices on the same Wi-Fi cannot reach each other.

(6) A Shell `ImportError: no module named 'mini_tracked_tank_robot_web'` means the WebServer library is not on the board. Use Thonny to save `mini_tracked_tank_robot.py` and `mini_tracked_tank_robot_web.py` to `lib/` on the board and run again.

(7) The page opens but tapping **Send to matrix** changes nothing on the display, which usually means the endpoints do not match: check whether the path registered by `server.route('/msg', on_msg)` matches the address used by `fetch` in the page, and make sure `server.handle()` keeps being called in the main loop — leave it out and nobody handles the requests.

(8) If not a single LED lights up, check the dot matrix wiring first — `CLK_PIN = 9` and `DIN_PIN = 8`; with CLK and DIN swapped nothing will display at all, so swap them and run again.
