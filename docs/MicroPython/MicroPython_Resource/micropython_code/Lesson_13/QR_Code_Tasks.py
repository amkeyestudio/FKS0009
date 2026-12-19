# QR code expression cards: scan a QR code and the 8x16 dot matrix shows a matching kaomoji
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
