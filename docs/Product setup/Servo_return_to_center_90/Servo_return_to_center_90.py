# Center a servo at 90 degrees - MicroPython version
# The pan-tilt servo uses IO42; for the gripper servo set SERVO_PIN to 11 and run again
from machine import Pin, PWM     # Pin and PWM output
import time                      # For delays

SERVO_PIN = 42                   # Servo signal pin: 42 pan-tilt, 11 gripper
FREQ = 50                        # Standard servo at 50 Hz, 20 ms period
MIN_US = 500                     # Pulse width for 0 degrees (microseconds)
MAX_US = 2500                    # Pulse width for 180 degrees (microseconds)

servo = PWM(Pin(SERVO_PIN), freq=FREQ)   # Start PWM at 50 Hz


def set_angle(angle):
    angle = max(0, min(180, angle))                        # Clamp to 0-180 degrees
    pulse = MIN_US + angle * (MAX_US - MIN_US) / 180        # Angle to pulse width
    servo.duty_u16(int(pulse / 20000 * 65535))             # Pulse width to 16-bit duty


set_angle(90)                                            # Move to 90 degrees and hold
print("Servo centered at 90 degrees. You can mount the horn now.")

while True:                      # Keep the script running so PWM keeps driving
    time.sleep(1)
