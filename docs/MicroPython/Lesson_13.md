### Lesson 13: TinyVision AI vision camera - QR Code Expression Cards

![](media/intro_20.jpg)

Wave a card printed with a QR code in front of the car and the dot matrix immediately shows a face: HAPPY gives a smiley, LOVE gives heart eyes, SAD gives a sad face. Five of the six cards show a still expression; the sixth, PARTY, runs a changing animation like a celebration. The car does not move in this lesson — the vision module reads the card and the dot matrix shows the face.

#### **13.1 Expected Behavior:**

- **Mounting B:** the lens faces forward, same as Lesson 12. This lesson uses no motors or pan-tilt servo — only the vision module and the dot matrix.

This lesson needs six expression cards: print the six below and cut them out (leave a white margin all round, do not cut into the code), then hold them about 10-25 cm in front of the camera.

:::{admonition} Tip
:class: tip
Search for "QR code generator" online and a number of free tools are available. Use whichever you prefer to generate the QR images (keep each code within about 10 characters).
:::

| HAPPY | PARTY | LOVE |
| :---: | :---: | :---: |
| ![](media/qr_happy.png) | ![](media/qr_party.png) | ![](media/qr_love.png) |
| SAD | SPEECHLESS | WINK |
| ![](media/qr_sad.png) | ![](media/qr_speechless.png) | ![](media/qr_wink.png) |

| Card | Display |
| --- | --- |
| `HAPPY` | Happy ^_^, held still |
| `PARTY` | Celebration animation: happy → laugh → love → happy → blank → happy, looping |
| `LOVE` | Heart eyes ♥_♥, held still |
| `SAD` | Sad T_T, held still |
| `SPEECHLESS` | Speechless -_-, held still |
| `WINK` | Wink >_~, held still |

The display starts with a happy face and the shell prints `QR expression cards ready`. After a card is scanned the face is held until a different card is scanned; removing the card or keeping the same card in view does not change it. Unlisted content is ignored and the current face is kept.

![](media/P13.gif)

#### **13.2 Test Code:**

```python
# QR code expression cards: scan a QR code and the 8×16 dot matrix shows a matching kaomoji
# Six cards: HAPPY / LOVE / SAD / SPEECHLESS / WINK show a still face, PARTY plays a celebration animation
import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

# ===== Animation parameters =====
BLINK_MS = 120          # Blank frame of the celebration animation
PARTY_FRAME_MS = 280    # Duration of each celebration frame

# ===== Expression numbers =====
FACE_HAPPY = 0
FACE_LOVE = 1
FACE_SAD = 2
FACE_SPEECHLESS = 3
FACE_WINK = 4
FACE_LAUGH = 5          # Used by the PARTY animation only
FACE_BLANK = 6          # Blank frame, used by the PARTY animation only

# ===== Expression bitmaps =====
# Column format: 16 bytes for 16 columns, 8 bits per byte for 8 rows, bit0 is the top row
FACE_DATA = (
    bytes([  # Happy ^_^
        0x00, 0x00, 0x04, 0x02, 0x04, 0x20, 0x40, 0x40,
        0x40, 0x40, 0x20, 0x04, 0x02, 0x04, 0x00, 0x00
    ]),
    bytes([  # Heart eyes ♥_♥
        0x00, 0x00, 0x06, 0x0C, 0x06, 0x20, 0x40, 0x40,
        0x40, 0x40, 0x20, 0x06, 0x0C, 0x06, 0x00, 0x00
    ]),
    bytes([  # Sad T_T
        0x00, 0x00, 0x04, 0x1C, 0x04, 0x40, 0x20, 0x20,
        0x20, 0x20, 0x40, 0x04, 0x1C, 0x04, 0x00, 0x00
    ]),
    bytes([  # Speechless -_-
        0x00, 0x00, 0x04, 0x04, 0x04, 0x00, 0x40, 0x40,
        0x40, 0x40, 0x00, 0x04, 0x04, 0x04, 0x00, 0x00
    ]),
    bytes([  # Wink >_~
        0x00, 0x00, 0x0A, 0x04, 0x00, 0x20, 0x40, 0x40,
        0x40, 0x40, 0x20, 0x04, 0x04, 0x04, 0x00, 0x00
    ]),
    bytes([  # Laugh ^o^, used by the PARTY animation
        0x00, 0x00, 0x04, 0x02, 0x04, 0x00, 0x40, 0xA0,
        0xA0, 0x40, 0x00, 0x04, 0x02, 0x04, 0x00, 0x00
    ]),
    bytes([  # Blank, used by the PARTY animation
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    ]),
)

# QR code text -> expression number, five still expression cards
QR_MAP = {
    'HAPPY': FACE_HAPPY,
    'LOVE': FACE_LOVE,
    'SAD': FACE_SAD,
    'SPEECHLESS': FACE_SPEECHLESS,
    'WINK': FACE_WINK,
}

car = MiniTrackedTankRobot()
car.Matrix_init(9, 8)      # Dot matrix only, no motors or pan-tilt servo
cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.QR)

cur_face = -1              # Current expression number
last_qr = ''               # Last card: only a different card triggers
anim_seq = []              # Animation frame sequence, stores expression numbers
anim_dur = []              # Duration of each frame
anim_step = 0              # Current frame index
anim_start = 0             # Start time of the current frame


def show_face(face):
    """Show one expression frame; skip if unchanged."""
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    car.Matrix_display(FACE_DATA[face])


def start_anim(seq, dur):
    """Start a looping animation: show the first frame, tick_anim advances the rest."""
    global anim_seq, anim_dur, anim_step, anim_start
    anim_seq = seq
    anim_dur = dur
    anim_step = 0
    anim_start = time.ticks_ms()
    show_face(anim_seq[0])


def tick_anim():
    """Advance the animation without blocking: switch frames when due, no sleep in the main loop."""
    global anim_step, anim_start
    if not anim_seq:
        return
    now = time.ticks_ms()
    if time.ticks_diff(now, anim_start) < anim_dur[anim_step]:
        return
    anim_start = now
    anim_step = (anim_step + 1) % len(anim_seq)   # Loop back to the first frame
    show_face(anim_seq[anim_step])


def on_card(qr):
    """Scanned a new card: show a face or start an animation."""
    key = qr.strip().upper()

    # PARTY card plays the celebration animation, looping
    if key == 'PARTY':
        # Happy -> laugh -> love -> happy -> blank -> happy, looping
        seq = [FACE_HAPPY, FACE_LAUGH, FACE_LOVE,
               FACE_HAPPY, FACE_BLANK, FACE_HAPPY]
        dur = [PARTY_FRAME_MS, PARTY_FRAME_MS, PARTY_FRAME_MS,
               PARTY_FRAME_MS, BLINK_MS, PARTY_FRAME_MS]
        start_anim(seq, dur)
        return

    # Five expression cards: look up and show the still face
    if key in QR_MAP:
        del anim_seq[:]    # Still display, stop any running animation
        show_face(QR_MAP[key])
    # Unlisted content is ignored, keeping the current face


show_face(FACE_HAPPY)       # Show happy as the initial expression
print('QR expression cards ready')
time.sleep(1)               # Wait for the module to finish switching mode

while True:
    cam.read()
    qr = cam.qr()

    # Respond only to a new card; no card or the same card keeps the current face
    if qr != '' and qr != last_qr:
        last_qr = qr
        print('QR code scanned: ', qr)
        on_card(qr)

    tick_anim()             # Advance the animation without blocking
    time.sleep_ms(20)       # Yield the CPU each cycle
```

:::{admonition} Note
:class: note
**This lesson needs three library files**: `01_QR_Code_Tasks.py` uses `mini_tracked_tank_robot.py` (dot matrix driver) and `aicam.py` (vision module driver). Keep all three in the same folder — the script will not run without them.
:::

#### **13.3 Flowchart:**

Each cycle reads the card, checks whether it is new, and dispatches a face or animation. The animation is advanced by non-blocking timing:

![](media/qr_face_flow.svg)

#### **13.4 Code Explanation:**

**(1) New-card check**

```python
while True:
    cam.read()
    qr = cam.qr()

    # Respond only to a new card; no card or the same card keeps the current face
    if qr != '' and qr != last_qr:
        last_qr = qr
        print('QR code scanned: ', qr)
        on_card(qr)
```

The camera scans many times per second, so the same card is read repeatedly. `last_qr` remembers the card that was just handled, so an identical card is skipped and the face is triggered once. This differs from the "clear on no card" pattern: `last_qr` is not cleared when the card is removed, so taking the card away and showing it again does not count as a new card — the face stays put. That is what makes it "scan once, hold".

**(2) PARTY animation frame sequence**

```python
def on_card(qr):
    """Scanned a new card: show a face or start an animation."""
    key = qr.strip().upper()

    # PARTY card plays the celebration animation, looping
    if key == 'PARTY':
        # Happy -> laugh -> love -> happy -> blank -> happy, looping
        seq = [FACE_HAPPY, FACE_LAUGH, FACE_LOVE,
               FACE_HAPPY, FACE_BLANK, FACE_HAPPY]
        dur = [PARTY_FRAME_MS, PARTY_FRAME_MS, PARTY_FRAME_MS,
               PARTY_FRAME_MS, BLINK_MS, PARTY_FRAME_MS]
        start_anim(seq, dur)
        return
```

`key` is the scanned content with surrounding whitespace stripped and converted to uppercase. Instead of a still face, the PARTY card passes six expression numbers and six durations to `start_anim()`: `seq` is the frame sequence and `dur` holds the milliseconds per frame. `tick_anim()` wraps back to frame 0 at the end, so the celebration repeats instead of stopping after one round.

**(3) Still faces from a lookup table**

```python
    # Five expression cards: look up and show the still face
    if key in QR_MAP:
        del anim_seq[:]    # Still display, stop any running animation
        show_face(QR_MAP[key])
    # Unlisted content is ignored, keeping the current face

```

The five still expression cards share one dictionary `QR_MAP`: the key is the QR text and the value is an expression number, and a match shows the corresponding bitmap. `del anim_seq[:]` empties the animation frame sequence, stopping any animation that may be playing so a still face is not overwritten by an old animation in the background. Unlisted content is ignored and the current face is kept.

**(4) Non-blocking advance**

```python
def tick_anim():
    """Advance the animation without blocking: switch frames when due, no sleep in the main loop."""
    global anim_step, anim_start
    if not anim_seq:
        return
    now = time.ticks_ms()
    if time.ticks_diff(now, anim_start) < anim_dur[anim_step]:
        return
    anim_start = now
    anim_step = (anim_step + 1) % len(anim_seq)   # Loop back to the first frame
    show_face(anim_seq[anim_step])

```

`time.ticks_ms()` is the time since power-on; `time.ticks_diff(now, anim_start)` is how long the current frame has been shown. If it is less than `anim_dur[anim_step]`, the function returns without calling `sleep` in the main loop. `(anim_step + 1) % len(anim_seq)` wraps the frame index back to 0 at the end for looping. PARTY uses this looping mode.

#### **13.5 Troubleshooting:**

##### **13.5.1 Experiment: QR Code Expression Cards**

(1) **The face changes only once while the card is held:** expected — the new-card check is working. Scan another card to change the face; to replay the same card's animation, scan a different card first and then scan it again.

(2) **PARTY stops after one flash:** check that `tick_anim()` uses the modulo loop rather than stopping at the last frame. Stopping at the last frame plays one round only, which looks like no animation.

(3) **Distance:** too close (under 5 cm) the camera cannot focus; too far (over 30 cm) the code is too small. 10-25 cm works best.

(4) **Content:** use plain uppercase letters. The code calls `strip()` and `upper()` on the scanned content, so surrounding spaces or lowercase input are handled automatically. What cannot be recovered is a misspelled letter, a space inside the word, or punctuation such as `Forward!`. Scan your printed card with a phone to confirm it reads `HAPPY` or `PARTY` in uppercase.
