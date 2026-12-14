### Project 4: Ultrasonic Obstacle Avoidance

#### **1. Introduction:**

![](media/intro_04.jpg)

Ultrasound for eyes, a servo for a neck, motors for legs, and the dot matrix for a face — all four parts take the stage together for the first time: the car reads the road for itself and decides which way to go around. It follows a single line: anything within 15 cm ahead counts as an obstacle, so it stops, measures each side in turn, and heads toward whichever side is more open.


#### **2. Parts List:**
The parts used in this lesson:

| Ultrasonic module ×1 | 9G servo (180°, with cross horn) ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_13.png) | ![](../media/kit_04.png) |
| Mini tracked tank robot bottom assembly ×1 | 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_02.png) | ![](../media/kit_06.png) | ![](../media/kit_03.png) |

** ⚠️ These parts were already fitted on the car in Chapter 2. This table is for reference only — nothing needs to be taken off and put back; the wiring notes below merely show how the connections are made, again for reference, so no assembly or disassembly is required. For the complete parts list, see the kit list in Section 1.4.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Ultrasonic | Trig = IO13, Echo = IO12 |
| Pan-tilt servo | IO42, 50 Hz, pulse width 500–2400 µs for 0–180° |
| Obstacle threshold | closeDistance = 15 cm (≤ 15 cm counts as an obstacle) |
| Left/right measuring angle | 180° left, 0° right, return to 90° center after measuring |
| Servo settling delay | 300 ms after each turn |
| Forward speed | goForward(150) |
| Turning speed | spinLeft / spinRight(255), for 500 ms |
| Dot matrix pins | CLK = IO9, DIN = IO8 |
| Debug serial | 115200 |

#### **4. Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Ultrasonic | Trig / Echo | IO13 / IO12 |
| Pan-tilt servo | Signal | IO42 |
| Left motor (channel A, AIN/AEN) | Direction / speed | IO38 / IO21 |
| Right motor (channel B, BIN/BEN) | Direction / speed | IO40 / IO41 |
| Dot matrix | CLK / DIN | IO9 / IO8 |

> **Note**: the components in the wiring diagram serve only to illustrate the connections. In practice you do not need to open up the ultrasonic module's housing.

> **Note**: the ESP32Servo library uses `ESP32PWM::allocateTimer(0)` to allocate a timer dedicated to the servo, avoiding conflicts with the motor PWM.

![](media/PRO4.png)

#### **5. Flowchart:**

The main loop has a single chain of decisions: measure ahead first and keep going if there is room; if not, stop, look to each side, turn toward the wider one, then go back to measuring.

![](media/avoid_flow.png)

#### **6. Test Code:**
```cpp
#include <ESP32Servo.h>  // Servo library

Servo myServo;  // Pan-tilt servo

// ===== Dot matrix display pins =====
#define CLK_Pin 9   // Clock, connect to dot matrix CLK
#define DIN_Pin 8   // Data, connect to dot matrix DIN

// ===== Ultrasonic module pins =====
const int trigPin = 13;  // Trigger, IO13
const int echoPin = 12;  // Echo, IO12

// Servo signal, GPIO42
const int servoPin = 42;

// ===== Distance thresholds =====
// Less than 15 cm counts as an obstacle; stop and measure left/right
const long closeDistance = 15;

long rightDistance = 0;  // Right-side distance
long leftDistance = 0;   // Left-side distance

// ===== Motor pins =====
#define MOTOR_AIN 38  // Left motor direction
#define MOTOR_AEN 21  // Left motor speed control
#define MOTOR_BIN 40  // Right motor direction
#define MOTOR_BEN 41  // Right motor speed control

// ===== Font bitmaps (16 columns x 8 rows) =====
// Heart: forward
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
  0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
};

// Exclamation mark: obstacle ahead
unsigned char alert_sign[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5f,
  0x5f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Look left: measure distance turning left
unsigned char look_left[] = {
  0x00, 0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00,
  0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00, 0x00
};

// Look right: measure distance turning right
unsigned char look_right[] = {
  0x00, 0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00,
  0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00, 0x00
};

// Down arrow: backward
unsigned char arrow_down[] = {
  0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7e, 0xfe,
  0xfe, 0x7e, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
};

// Left arrow: turn left
unsigned char arrow_left[] = {
  0x00, 0x00, 0x00, 0x18, 0x3c, 0x7e, 0xff, 0x18,
  0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x00, 0x00
};

// Right arrow: turn right
unsigned char arrow_right[] = {
  0x00, 0x00, 0x00, 0x18, 0x18, 0x18, 0x18, 0x18,
  0x18, 0xff, 0x7e, 0x3c, 0x18, 0x00, 0x00, 0x00
};

void setup() {
  Serial.begin(115200);
  Serial.println("Ultrasonic obstacle avoidance started");

  // Initialize dot matrix pins and clear display
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);

  pinMode(trigPin, OUTPUT);  // Trig output
  pinMode(echoPin, INPUT);   // Echo input

  // Direction pins as output
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);

  // Speed pins PWM: 1 kHz, 8-bit
  ledcAttach(MOTOR_BEN, 1000, 8);
  ledcAttach(MOTOR_AEN, 1000, 8);

  // Stop on power on
  stopCar();

  // Dedicated servo timer to avoid conflict with motor PWM
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);  // Servo 50 Hz
  // Pulse width 500~2400 µs corresponds to 0~180° (SG90 type)
  // For larger servos like MG995, just use attach(servoPin)
  myServo.attach(servoPin, 500, 2500);

  // Return to center and show the idle pattern
  myServo.write(90);
  matrix_display(heart);
  delay(1000);
}

void loop() {
  // Measure the distance ahead
  long distance = getDistance();

  Serial.print("Distance ahead: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance <= closeDistance) {
    // Obstacle: stop and show the exclamation mark
    stopCar();
    matrix_display(alert_sign);
    delay(150);

    // Turn pan-tilt to one side and measure that side
    matrix_display(look_left);
    myServo.write(180);            // Pan-tilt turns to 180°
    delay(300);                    // Wait for the servo to reach position
    leftDistance = getDistance();
    delay(100);

    // Turn pan-tilt to the other side and measure that side
    matrix_display(look_right);
    myServo.write(0);              // Pan-tilt turns to 0°
    delay(300);
    rightDistance = getDistance();
    delay(100);

    myServo.write(90);             // Return to face forward

    // Turn toward the side with more space
    if (rightDistance > leftDistance) {
      spinRight(255);
    } else {
      spinLeft(255);
    }
    delay(500);

  } else {
    // No obstacle, keep moving forward
    goForward(150);
  }

  delay(100);
}

// Measure distance, return centimeters
int getDistance() {
  long duration;  // Round-trip time (µs)
  int distance;   // Distance (cm)

  // Pull low first for a clean start level
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 10 µs high pulse triggers emission
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Echo HIGH pulse width is the round-trip time
  duration = pulseIn(echoPin, HIGH);

  // Speed of sound 0.034 cm/µs, divide by 2 to remove the return trip
  distance = duration * 0.034 / 2;

  // Set 0 if outside 2~300 cm
  if (distance < 2 || distance > 300) {
    distance = 0;
  }

  return distance;
}

// ===== Motor control =====
// Signed speed: forward / reverse / 0 stop
void driveMotors(int rightSpeed, int leftSpeed) {
  rightSpeed  = constrain(rightSpeed,  -255, 255);  // Clamp to ±255
  leftSpeed = constrain(leftSpeed, -255, 255);

  // Right wheel (channel B)
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);  // Direction is set by the direction pin; here only the duty cycle is given
  }

  // Left wheel (channel A)
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }
}

// Each action is bound to a dot matrix pattern
void goForward(int speed)  {
  matrix_display(heart);        // Forward: heart
  driveMotors(speed, speed);
}

void goBackward(int speed) {
  matrix_display(arrow_down);   // Backward: down arrow
  driveMotors(-speed, -speed);
}

void spinRight(int speed)  {
  matrix_display(arrow_left);   // Spot turn right, dot matrix shows left arrow
  driveMotors(-speed, speed);
}

void spinLeft(int speed)   {
  matrix_display(arrow_right);  // Spot turn left, dot matrix shows right arrow
  driveMotors(speed, -speed);
}

void stopCar() {
  driveMotors(0, 0);            // Stop: duty cycle set to zero
}

// ===== Dot matrix driver (software I2C) =====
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

  // 0x8A: display on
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
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(3);

    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(3);

    send_data = send_data >> 1;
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

After power-on, the pan-tilt returns to center, the dot matrix displays a heart and the car drives straight; each round prints **Distance ahead: XX cm** to the serial port:

1. **No obstacle** (distance > 15 cm): keep going straight, heart on the dot matrix.
2. **Obstacle ahead** (distance ≤ 15 cm): stop and flash the exclamation mark; swing the pan-tilt to one side, show the **look-left** icon and measure, then swing to the other side, show **look-right** and measure; compare the two distances, turn for 500 ms toward the side with more space, then recenter and carry straight on.

If the car steers around an obstacle in front instead of pushing against it, and the dot matrix state changes along with the actions, it is running correctly.

![](media/A4.gif)

![](media/C_04.png)

#### **8. Code Explanation:**

**(1) The servo needs its own timer**

```cpp
  // Dedicated servo timer to avoid conflict with motor PWM
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);  // Servo 50 Hz
  // Pulse width 500~2400 µs corresponds to 0~180° (SG90 type)
  // For larger servos like MG995, just use attach(servoPin)
  myServo.attach(servoPin, 500, 2500);
```

The motors already use LEDC channels and the servo runs at 50 Hz, so they compete for the same hardware timers; the result is a jittering servo or erratic motor speed. `allocateTimer()` reserves one before `attach()` — without it, `attach()` may fail silently and the servo never moves. `setPeriodHertz(50)` is the standard 20 ms period; `attach(pin, 500, 2500)` maps 500-2500 microseconds to 0-180 degrees. Use `ESP32Servo.h` on the ESP32, not `Servo.h`.

**(2) getDistance() is a function because it is called three times**

```cpp
  // Set 0 if outside 2~300 cm
  if (distance < 2 || distance > 300) {
    distance = 0;
  }

  return distance;
}
```

The body is identical to lesson 3 — pull low, 10 microsecond pulse, `pulseIn()`, multiply by 0.034 and divide by 2, out-of-range to 0 — so it is not repeated here. Wrapping it in a function lets the loop measure front, left and right with three calls; written inline, that would be three copies of the same code and you would forget to update one.

**(3) Check the front first; `> 0` filters invalid readings**

```cpp
  // Measure the distance ahead
  long distance = getDistance();

  Serial.print("Distance ahead: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance <= closeDistance) {
```

`closeDistance = 15` is the only threshold: above 15 cm the `else` branch drives forward, at or below it the car avoids. `distance > 0` blocks lesson 3's convention that an out-of-range reading returns 0 — without it, an empty road looks like an obstacle and the car stops to look around. Real readings cannot fall below 2 cm, so this check never hides a genuinely close obstacle.

**(4) Wait for the servo before measuring**

```cpp
    // Turn pan-tilt to one side and measure that side
    matrix_display(look_left);
    myServo.write(180);            // Pan-tilt turns to 180°
    delay(300);                    // Wait for the servo to reach position
    leftDistance = getDistance();
    delay(100);
```

`write()` only sets a target angle; a 9G servo needs about 0.3 s to swing 180 degrees, so measuring immediately gives the previous direction. The `delay(100)` that follows lets the last ultrasonic ping fade so the next reading is not skewed. Do the same on the right, then `write(90)` to recenter — otherwise the car drives with a crooked head.

**(5) Pick a side, turn by time**

```cpp
    // Turn toward the side with more space
    if (rightDistance > leftDistance) {
      spinRight(255);
    } else {
      spinLeft(255);
    }
    delay(500);
```

Turn toward the larger reading at full speed 255; a tie falls to `else` (turn left), giving a definite behavior when both sides are blocked. With no encoder, the angle is estimated as speed multiplied by time: 500 ms at full speed is roughly 60-90 degrees. Low battery or a slippery floor reduces the angle; increase the time if the turn falls short.

#### **9. Troubleshooting:**

(1) The pan-tilt turns but the reading is not straight to the side: you measured before the servo reached its position after `write(180)`. Those two `delay(300)` calls cannot be skipped — wait for the pan-tilt to settle before reading, and the direction will line up.

(2) While driving straight the nose stays crooked and the ultrasonic sensor looks off to an angle: you forgot `write(90)` to recenter after measuring left and right. Add that line after the distance comparison.

(3) The left/right decision is always backwards: first confirm how the servo is mounted — 180° should point to the car's left and 0° to its right, and the two distance variables are named on that premise. If the servo is mounted the other way round, or the pulse range passed to `attach()` has been changed so the midpoint shifts, the names no longer match the real directions and the side choice flips too. Lift the car off the ground and call `write(180)` manually to see which way the pan-tilt turns — quicker than reading the code.
