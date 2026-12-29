# Color_Buzzer.py - Singing and Dancing Car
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
