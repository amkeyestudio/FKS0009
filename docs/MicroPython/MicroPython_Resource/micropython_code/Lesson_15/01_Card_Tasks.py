import time
from mini_tracked_tank_robot import MiniTrackedTankRobot
from aicam import AiCam

PAN_CENTER = 90            # Mounting B: level the pan-tilt straight ahead, camera forward

SPEED_MOVE = 150           # Forward speed
SPEED_TURN_OUT = 150       # Outer wheel speed when turning
SPEED_TURN_IN = 50         # Inner wheel speed when turning
SPEED_SPIN = 150           # Speed for turning around in place
ACTION_TIME = 1000         # Forward / turn duration (ms)
UTURN_TIME = 1500          # Turn-around duration (ms), fine-tune for your car

FACE_EYES = 0
FACE_SMILE = 1

eyes = bytes([
    0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
    0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
])
smile = bytes([
    0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
    0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
])

car = MiniTrackedTankRobot()
car.Motor_init()
car.Servo_init(42)
car.Matrix_init(9, 8)

car.Servo_set_angle(PAN_CENTER)   # Level the lens straight ahead at startup (Mounting B)
car.stop_motor()
time.sleep_ms(300)

cam = AiCam()
cam.begin(tx=17, rx=18)
cam.setMode(cam.CARD)              # Card recognition mode

cur_face = -1
last_card = ''


def show_face(face):
    global cur_face
    if face == cur_face:
        return
    cur_face = face
    if face == FACE_EYES:
        car.Matrix_display(eyes)
    else:
        car.Matrix_display(smile)


def do_task(card):
    show_face(FACE_SMILE)

    key = card.strip().upper()     # Trim and uppercase before comparing

    if key == 'STRAIGHT':
        car.forward(SPEED_MOVE, SPEED_MOVE)                    # Forward
    elif key == 'LEFT':
        car.drive(SPEED_TURN_IN, SPEED_TURN_OUT)               # Left slow, right fast, arc left
    elif key == 'RIGHT':
        car.drive(SPEED_TURN_OUT, SPEED_TURN_IN)               # Left fast, right slow, arc right
    elif key == 'UTURN':
        car.drive(-SPEED_SPIN, SPEED_SPIN)                     # Spin left in place to turn around
    else:
        return                                                 # Not one of the four cards, do nothing

    time.sleep_ms(UTURN_TIME if key == 'UTURN' else ACTION_TIME)
    car.stop_motor()                                           # Stop when time is up


show_face(FACE_EYES)
print('Traffic card car ready')
time.sleep(1)              # Wait for the mode switch to finish

while True:
    cam.read()
    card = cam.card()

    # No card in view: clear last_card to unlock
    if card == '':
        last_card = ''
        car.stop_motor()
        show_face(FACE_EYES)
        time.sleep_ms(20)
        continue

    # Same card still held: skip, do not repeat
    if card == last_card:
        time.sleep_ms(20)
        continue

    # New card: record first, then act, to avoid repeat triggers
    last_card = card
    print('Card recognized: ', card)
    do_task(card)
    cam.flush()            # Discard old frames buffered during the action

    time.sleep_ms(20)
