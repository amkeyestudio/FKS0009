### Lesson 14: TinyVision AI vision camera - Singing and Dancing Car

![](media/lesson_intro_09_5.jpg)

The car does more than see colors and push blocks — it can sing. Hold your face up to the lens on power-up and it grins, sings Happy Birthday once, then switches to color recognition automatically. After that, a red card plays Jingle Bells, yellow plays Twinkle Twinkle Little Star, green plays a We Wish You a Merry Christmas, and blue plays Ode to Joy, all while the car spins and sways on the spot. Four colors, four songs, with a dot matrix smile — like a little dog that sings and dances.

#### **14.1 Expected Behavior:**

- **Mounting B:** the lens faces forward, same as Lesson 12.

On power-up, hold your face about 10–15 cm in front of the lens; the car sings Happy Birthday once, then automatically switches to color recognition. Then hold red, yellow, green and blue cards (or building blocks) up in turn — each color triggers one song:

| Target | Mode | Song | Notes | dot matrix |
| --- | --- | --- | :---: | --- |
| Face | `face` | Happy Birthday | 25 | Smiley |
| Red `RED` | `color` | Jingle Bells | 25 | Smiley |
| Yellow `YELLOW` | `color` | Twinkle Twinkle Little Star | 42 | Smiley |
| Green `GREEN` | `color` | We Wish You a Merry Christmas | 27 | Smiley |
| Blue `BLUE` | `color` | Ode to Joy | 30 | Smiley |

The face triggers only once; after singing, the car switches permanently to color mode and no longer looks for a face. A color card held still plays once; after the song it pauses 1 second and the smile stays on. Take the card away and hold it back up to trigger it again. While singing, the car spins and sways on the spot, then makes a reverse turn to restore its starting orientation before stopping. When idle, the dot matrix shows two eyes glancing left and right, switching direction every 0.5 seconds.

![](media/P14.gif)

#### **14.2 Test Code:**

```python
# 01_Color_Buzzer.py - Singing and Dancing Car
# The vision module recognizes a face first, then colors; a passive buzzer sings while the car spins and dances on the spot
# Passive buzzer is on the expansion board at IO10, sounds via PWM frequency

import time
from machine import Pin, PWM
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

# =====Buzzer=====
BUZZER_PIN = 10             # Onboard passive buzzer IO10
buzzer = PWM(Pin(BUZZER_PIN))
buzzer.duty_u16(0)          # Muted on power-up

# =====Dance speed=====
SPEED_DANCE = 100           # Speed of the in-place spin while singing

# =====Face index=====
FACE_LOOK_LEFT = 0          # Look left
FACE_LOOK_RIGHT = 1         # Look right
FACE_SMILE = 2              # Smile: target color recognized

LOOK_INTERVAL = 500         # Left/right look switch interval (ms)

# 16 bytes for 16 columns, each byte is one column of 8 rows, bit0 is the top row

look_left = bytes([         # Look left: pupils shifted left
    0x00, 0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00,
    0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00, 0x00
])
look_right = bytes([        # Look right: pupils shifted right
    0x00, 0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00,
    0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00, 0x00
])
smile = bytes([             # Smile: target color recognized
    0x00, 0x00, 0x1c, 0x02, 0x02, 0x02, 0x5c, 0x40,
    0x40, 0x5c, 0x02, 0x02, 0x02, 0x1c, 0x00, 0x00
])

# =====Scale frequency table=====
# Indices 0-6 low, 7-13 middle, 14-20 high
doremi = [
    262, 294, 330, 349, 392, 440, 494,
    523, 587, 659, 698, 784, 880, 988,
    1047, 1175, 1319, 1397, 1568, 1760, 1967
]

# Numbered notation: subtract 1 for the doremi index
happybirthday = [           # Happy Birthday, 25 notes
    5, 5, 6, 5, 8, 7,
    5, 5, 6, 5, 9, 8,
    5, 5, 12, 10, 8, 7, 6,
    11, 11, 10, 8, 9, 8
]
happy_meter = [             # Beats per note, times 200 ms gives the duration
    1, 1, 2, 2, 2, 4,
    1, 1, 2, 2, 2, 4,
    1, 1, 2, 2, 2, 2, 2,
    1, 1, 2, 2, 2, 4
]

jinglebells = [             # Jingle Bells, 25 notes
    3, 3, 3, 3, 3, 3, 3,
    5, 8, 9, 10,
    11, 11, 11, 11, 11,
    10, 10, 10, 10,
    9, 9, 10, 9, 5
]
jingle_meter = [
    1, 1, 2, 1, 1, 2, 1,
    1, 1, 1, 2,
    1, 1, 1, 1, 2,
    1, 1, 1, 1,
    1, 1, 1, 1, 2
]

merrychristmas = [          # We Wish You a Merry Christmas, 27 notes
    5, 8, 8, 9, 8, 7, 6, 6,
    9, 9, 10, 9, 8, 7,
    5, 10, 10, 11, 10, 9, 8,
    6, 5, 6, 9, 7, 8
]
merry_meter = [
    1, 1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 4
]

twinkle = [                 # Twinkle Twinkle Little Star, 42 notes
    1, 1, 5, 5, 6, 6, 5,
    4, 4, 3, 3, 2, 2, 1,
    5, 5, 4, 4, 3, 3, 2,
    5, 5, 4, 4, 3, 3, 2,
    1, 1, 5, 5, 6, 6, 5,
    4, 4, 3, 3, 2, 2, 1
]
twinkle_meter = [           # First 6 notes of each phrase 1 beat, last note 2 beats
    1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 2
]

odejoy = [                  # Ode to Joy, 30 notes
    3, 3, 4, 5, 5, 4, 3, 2, 1, 1, 2, 3, 3, 2, 2,
    3, 3, 4, 5, 5, 4, 3, 2, 1, 1, 2, 3, 2, 1, 1
]
odejoy_meter = [            # Each note 1 beat, phrase endings 2 and 4 beats
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4
]

car = MiniTrackedTankRobot()
car.Motor_init()            # Motor direction pins initialized
car.Matrix_init(9, 8)       # Dot matrix CLK=9 DIN=8
car.stop_motor()            # Stop the car on power-up

cam = AiCam()               # Vision module instance
cam.begin(tx=17, rx=18)     # Development board TX -> module RX, RX <- module TX
cam.setMode(cam.FACE)       # Face mode first: sing Happy Birthday on seeing a face, then switch to color mode automatically
time.sleep_ms(1000)         # Wait for the module to finish switching

last_color = ''             # Last triggered color, for de-duplication
cur_face = -1               # Current face, -1 means none shown
looking_left = True         # Current direction of the eyes
last_look = 0               # Time of the last direction switch
color_stage = False         # Current stage: False for face, True for color


def show_face(face):
    global cur_face
    if face == cur_face:     # Face unchanged
        return
    cur_face = face
    if face == FACE_LOOK_LEFT:
        car.Matrix_display(look_left)
    elif face == FACE_LOOK_RIGHT:
        car.Matrix_display(look_right)
    else:
        car.Matrix_display(smile)


def play_song(notes, beats):
    # Sound note by note while the car spins left and right: one cycle every 8 notes, first 4 left, last 4 right
    # Left and right turn times are accumulated by beats; after the song a reverse turn cancels the net rotation and restores the starting orientation
    net_spin = 0                         # Net rotation time in ms: left positive, right negative
    for i in range(len(notes)):
        freq = doremi[notes[i] - 1]     # Numbered notation minus 1 gives the frequency
        buzzer.freq(freq)                # Set the frequency to sound
        buzzer.duty_u16(32768)           # 50% duty cycle, drives the buzzer
        ms = beats[i] * 200 + 20         # Turn time for this note: sounding + pause
        if (i % 8) < 4:
            car.drive(-SPEED_DANCE, SPEED_DANCE)   # First 4 beats turn left
            net_spin += ms               # Left turn adds positive
        else:
            car.drive(SPEED_DANCE, -SPEED_DANCE)   # Last 4 beats turn right
            net_spin -= ms               # Right turn adds negative
        time.sleep_ms(beats[i] * 200)    # Hold for the beat
        buzzer.duty_u16(0)               # Sound off
        time.sleep_ms(20)                # Pause between notes
    # Return: rotate back by the net amount so the car faces its starting direction
    if net_spin > 0:
        car.drive(SPEED_DANCE, -SPEED_DANCE)  # Turned left too much, compensate right
        time.sleep_ms(net_spin)
    elif net_spin < 0:
        car.drive(-SPEED_DANCE, SPEED_DANCE)  # Turned right too much, compensate left
        time.sleep_ms(-net_spin)
    car.stop_motor()                     # Stop after returning


show_face(FACE_LOOK_LEFT)    # Look left on power-up
print('Face first: Happy Birthday; then four colors (red Jingle Bells / yellow Twinkle / green Christmas / blue Ode to Joy)')

while True:
    cam.read()               # Read the serial port and update the buffer

    # =====Stage 1: face mode, sing Happy Birthday once on seeing a face, then switch to color mode=====
    if not color_stage:
        if cam.faceDetected():
            show_face(FACE_SMILE)                    # Show a smile while singing
            play_song(happybirthday, happy_meter)    # Happy Birthday, blocks internally
            cam.flush()                              # Discard data queued while singing
            cam.setMode(cam.COLOR)                   # Switch to color mode once
            time.sleep_ms(1000)                      # Wait for the module to finish switching
            cam.flush()                              # Flush stale frames from the switch again
            cam.clearColor()                         # Clear the color buffer
            color_stage = True                       # Enter the color stage, never return to face
            show_face(FACE_SMILE)                    # Keep the smile after singing
            continue

    # =====Stage 2: color mode, four colors each play a song=====
    else:
        color = cam.color()      # Current recognized color

        # Target removed or not one of the four colors, unlock to allow next trigger
        if color not in ('RED', 'YELLOW', 'GREEN', 'BLUE'):
            last_color = ''

        # New target color: four colors each play a song
        if color in ('RED', 'YELLOW', 'GREEN', 'BLUE') and color != last_color:
            last_color = color               # Record first to avoid repeated triggers
            show_face(FACE_SMILE)            # Show a smile while singing
            if color == 'RED':
                play_song(jinglebells, jingle_meter)
            elif color == 'YELLOW':
                play_song(twinkle, twinkle_meter)
            elif color == 'GREEN':
                play_song(merrychristmas, merry_meter)
            else:
                play_song(odejoy, odejoy_meter)
            cam.flush()                      # Discard data queued while singing
            cam.clearColor()                 # Clear the color buffer
            show_face(FACE_SMILE)            # Keep the smile after singing
            time.sleep_ms(1000)              # Pause 1 second before watching again
            continue

    # Idle: eyes look left and right (shared by both stages)
    now = time.ticks_ms()
    if time.ticks_diff(now, last_look) >= LOOK_INTERVAL:
        last_look = now                  # Record this switch time
        looking_left = not looking_left  # Flip left/right
        show_face(FACE_LOOK_LEFT if looking_left else FACE_LOOK_RIGHT)

    time.sleep_ms(20)                    # Yield the CPU to avoid spinning
```

:::{admonition} Note
:class: note
This lesson uses three files: `01_Color_Buzzer.py`, `aicam.py`, and `mini_tracked_tank_robot.py`. The last two are board libraries and must be copied into the board's `/lib` directory first; save `01_Color_Buzzer.py` in the board root and press F5 in Thonny to run it online. A missing file causes an `ImportError`.
:::

#### **14.3 Flowchart:**

On power-up it enters face mode; after detecting a face and singing Happy Birthday it switches to color mode. From then on each loop reads the color, and a new target color selects a song and starts the song-and-dance; when the song ends it clears the buffer and returns to idle:

![](media/color_buzzer_flow.svg)

#### **14.4 Code Explanation:**

**(1) Face first, then switch to color**

```python
cam = AiCam()               # Vision module instance
cam.begin(tx=17, rx=18)     # Development board TX -> module RX, RX <- module TX
cam.setMode(cam.FACE)       # Face mode first: sing Happy Birthday on seeing a face, then switch to color mode automatically
```

`color` and `face` are mutually exclusive modes — the module runs only one algorithm at a time and cannot recognize a face and a color simultaneously. So the flow is split into stages: power up with `setMode(cam.FACE)`, and use `color_stage` in the main loop to track the current stage. When `cam.faceDetected()` is true, sing Happy Birthday once, then call `setMode(cam.COLOR)` to switch to color mode, set `color_stage` to `True`, and never return to face mode. Switching takes a few hundred milliseconds for the module to restart recognition, so `setMode()` is followed by `time.sleep_ms(1000)`, and `cam.flush()` is called twice to discard frames queued during the switch — without that cleanup, stale face-mode data would be misread as a color event.

**(2) Drive a passive buzzer with PWM**

```python
BUZZER_PIN = 10             # Onboard passive buzzer IO10
buzzer = PWM(Pin(BUZZER_PIN))
buzzer.duty_u16(0)          # Muted on power-up
```

MicroPython has no Arduino `tone()`, so a passive buzzer needs its own PWM object: the frequency sets the pitch and the duty cycle drives the voltage. Set the duty cycle to 0 at power-up to mute; while sounding, call `buzzer.freq(freq)` for the frequency and `buzzer.duty_u16(32768)` for a 50% duty cycle, then set it back to 0 to stop. `PWM(Pin(10))` uses the fixed pin IO10 of the onboard buzzer — no external wiring.

**(3) A song is just a list of numbered notation**

```python
jinglebells = [             # Jingle Bells, 25 notes
    3, 3, 3, 3, 3, 3, 3,
    5, 8, 9, 10,
    11, 11, 11, 11, 11,
    10, 10, 10, 10,
    9, 9, 10, 9, 5
]
jingle_meter = [
    1, 1, 2, 1, 1, 2, 1,
    1, 1, 1, 2,
    1, 1, 1, 1, 2,
    1, 1, 1, 1,
    1, 1, 1, 1, 2
]
```

Take Jingle Bells, triggered by red, as an example: the list stores numbered notation, not frequencies. Subtract 1 from a number to index the `doremi[]` frequency table: 3 maps to `doremi[2]` = 330 Hz (mi), and 5 maps to `doremi[4]` = 392 Hz (sol). Each song has a matching beat list (such as `jingle_meter`); beats times 200 ms is the note duration. The four songs differ in length — Jingle Bells 25 notes, Twinkle Twinkle Little Star 42, We Wish You a Merry Christmas 27, Ode to Joy 30 — and `play_song()` takes the note and beat lists, using `len(notes)` for the count instead of passing it separately (the main difference from the Arduino version). The Happy Birthday sung in the face stage is stored the same way as `happybirthday`.

**(4) Singing and dancing share one loop, and the car returns to start**

```python
    net_spin = 0                         # Net rotation time in ms: left positive, right negative
    for i in range(len(notes)):
        freq = doremi[notes[i] - 1]     # Numbered notation minus 1 gives the frequency
        buzzer.freq(freq)                # Set the frequency to sound
        buzzer.duty_u16(32768)           # 50% duty cycle, drives the buzzer
        ms = beats[i] * 200 + 20         # Turn time for this note: sounding + pause
        if (i % 8) < 4:
            car.drive(-SPEED_DANCE, SPEED_DANCE)   # First 4 beats turn left
            net_spin += ms               # Left turn adds positive
        else:
            car.drive(SPEED_DANCE, -SPEED_DANCE)   # Last 4 beats turn right
            net_spin -= ms               # Right turn adds negative
        time.sleep_ms(beats[i] * 200)    # Hold for the beat
        buzzer.duty_u16(0)               # Sound off
        time.sleep_ms(20)                # Pause between notes
    # Return: rotate back by the net amount so the car faces its starting direction
    if net_spin > 0:
        car.drive(SPEED_DANCE, -SPEED_DANCE)  # Turned left too much, compensate right
        time.sleep_ms(net_spin)
    elif net_spin < 0:
        car.drive(-SPEED_DANCE, SPEED_DANCE)  # Turned right too much, compensate left
        time.sleep_ms(-net_spin)
    car.stop_motor()                     # Stop after returning
```

For every note, the motor turns too: the first 4 notes turn left, the last 4 turn right (`i % 8 < 4`), cycling every 8 notes so the car draws a "four beats left, four beats right" circle on the spot. During `time.sleep_ms(beats[i] * 200)` the buzzer keeps sounding and the motor keeps turning, and `duty_u16(0)` silences for 20 ms between notes to form a gap. `car.drive()` is the board library's differential drive; giving the left and right wheels opposite signs spins the car in place.

The problem is that the note count is not always a multiple of 8 and the beats differ, so the accumulated left and right turn times do not match — the car ends up facing a crooked direction. `net_spin` records left turn time as positive and right as negative, summing to the net rotation; after the song it turns back by the same amount using the sign, bringing the net rotation to zero so the car faces its starting direction before stopping.

**(5) The target color must be removed to unlock, or it keeps singing**

```python
    # Target removed or not one of the four colors, unlock to allow next trigger
    if color not in ('RED', 'YELLOW', 'GREEN', 'BLUE'):
        last_color = ''
```

The camera scans more than ten times a second, so the same card is read over and over. A recognized target color is written to `last_color`, and the same color on the next read is skipped, so each song plays once. **Only when the card is removed and no target color is in view is `last_color` cleared**, allowing a second trigger when it is held back up. `cam.flush()` drops serial data queued while singing, and `cam.clearColor()` clears the color buffer so an old color is not read again right after the song.

#### **14.5 Troubleshooting:**
##### **14.5.1 Experiment: Singing and Dancing Car**

(1) **It keeps singing while the card is held still**: normally each song plays once. If it repeats, check whether the card is wobbling at the edge of the frame — a color that comes and goes keeps clearing `last_color`. Hold the card steady and face the lens squarely.

(2) **The buzzer is silent**: confirm it is a passive buzzer (onboard IO10); a passive buzzer needs a PWM frequency to sound, while an active buzzer only needs a high level and will not sing notes here. Try `buzzer.freq(440); buzzer.duty_u16(32768)` on its own in Thonny to check for sound.

(3) **`ImportError`**: all three files are required — `01_Color_Buzzer.py` in the board root, and `aicam.py` and `mini_tracked_tank_robot.py` in `/lib`. Check the paths on the board with the Thonny file panel.

(4) **A color is recognized but the song is wrong**: the four color mappings are in the `if/elif` of the main loop — red = Jingle Bells, yellow = Twinkle Twinkle Little Star, green = We Wish You a Merry Christmas, blue = Ode to Joy. Check that the card color is pure; under warm light yellow is often read as red, so switch to white light and try again.

(5) **The spin is too large or too small**: `SPEED_DANCE` (default 100) controls the dance speed; tune it between 60 and 150 to find a suitable amplitude. Too fast and the car flings itself off the field, too slow and the dancing is not visible.

(6) **Color recognition does not respond after the face song**: after the face stage calls `setMode(cam.COLOR)` there is a 1-second delay for the module to switch, and cards held up during that window have no effect — wait 1 second and hold it up again. If it still does not respond, check the Thonny serial output for the post-switch message — the module recognizes only one mode, and if it never switched it stays in the face stage.
