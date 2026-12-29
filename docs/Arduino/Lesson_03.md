### Lesson 3: Ultrasonic Sensing

#### **3.1 Introduction:**

![](media/intro_03.jpg)

How does the car see the world? With a small module that shouts 40 kHz bursts — far above human hearing — and times the echo to work out how far away something is. This lesson puts it to three uses: reporting distance (Experiment 1), dodging obstacles (Experiment 2), and following you around (Experiment 3). One pair of eyes, three personalities.

#### **3.2 Parts List:**

Parts used in this lesson:

| Ultrasonic module ×1 | 9G servo (180°, with cross arm) ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_13.png) | ![](../media/kit_04.png) |
| Mini tracked tank robot chassis ×1 | 8×16 LED dot matrix ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_02.png) | ![](../media/kit_06.png) | ![](../media/kit_03.png) |

**⚠️These parts were installed on the car in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. For the complete kit, see the parts list in Section 1.4.**

#### **3.3 Principle:**

![](media/principle_03_ultrasonic.svg)

The HC-SR04 measures time: it sends a burst of sound and starts timing, then stops when the echo returns. The speed of sound is known, so the round-trip time gives the distance. The module works at 40 kHz, above the range of human hearing.

##### **3.3.1 Timing**

![](media/principle_03_timing.svg)

A high pulse of at least 10 µs on Trig makes the module emit eight cycles at 40 kHz; it then raises Echo and keeps it high until the echo arrives. That high period is the sound's round-trip time — it does not include the eight transmit cycles (about 200 µs).

##### **3.3.2 From time to centimetres**

Sound travels at roughly 340 m/s, or 0.034 cm/µs. Multiplying the Echo width by that figure gives the round-trip distance; halve it for one way:

distance(cm) = t(µs) × 0.034 / 2

At t = 588 µs, 588 × 0.034 = 20 cm is the total round trip, and 20 / 2 = 10 cm is the distance to the obstacle.

##### **3.3.3 Blind zone**

The module has separate transmitter and receiver transducers; after sending it must wait for the residual vibration to decay before the receiver listens. That recovery corresponds to about 2 cm, so anything closer reads as a jumping value or 0. The far end is 300 cm; beyond it no usable echo returns and the program treats the reading as 0.

#### **3.4 Experiment 1: Ultrasonic Distance Measurement**

A bat in a pitch-dark cave shouts and listens for the echo to tell whether a wall is ahead. An ultrasonic module does the same thing with a sound too high for human ears to hear: 40 kHz. This lesson does no judging and no obstacle avoidance — it simply reads the distance steadily and prints a line to the serial port every second.

##### **3.4.1 Expected Behavior:**

With the Serial Monitor open (baud rate 115200), a distance value is printed once per second in the form **Distance: XX cm**:

- With nothing ahead or a distance beyond 300 cm, it shows **Distance: 0 cm**;
- With a hand or a book moved in front of the car, the value follows the distance, falling as the object comes closer and rising as it moves away.

![](media/C_03.png)

##### **3.4.2 Test Code:**

```cpp
// Ultrasonic module pins
const int trigPin = 13;  // Trigger, IO13
const int echoPin = 12;  // Echo, IO12

// Measurement variables
long duration;   // Round-trip time (µs)
int distance;    // Distance (cm)

void setup() {
  // Baud rate 115200
  Serial.begin(115200);
  
  pinMode(trigPin, OUTPUT); // Trig output
  pinMode(echoPin, INPUT);  // Echo input
}

void loop() {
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
    
  // Measuring range 2~300 cm, set 0 if out of range
  if(distance < 2 || distance > 300){
    distance = 0;
  }

  // Serial output
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Measure once per 1 s
  delay(1000);
}
```

##### **3.4.3 Code Explanation:**

**(1) A 10 microsecond high pulse is the trigger**

```cpp
  // Pull low first for a clean start level
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 10 µs high pulse triggers emission
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
```

The module emits eight 40 kHz pulses when Trig stays high for at least 10 microseconds. The 2 microsecond low before that is not filler: the pin's level at the end of the previous reading is uncertain, and pulling it low gives the module a clean starting edge.

**(2) pulseIn() measures the round-trip time**

```cpp
  // Echo HIGH pulse width is the round-trip time
  duration = pulseIn(echoPin, HIGH);

  // Speed of sound 0.034 cm/µs, divide by 2 to remove the return trip
  distance = duration * 0.034 / 2;
```

`pulseIn()` waits for Echo to go high, then counts how many microseconds it stays high; with no echo it returns 0 after a one-second timeout. That wait is blocking — with nothing ahead, the main loop stalls for a full second. Sound travels about 0.034 cm per microsecond, but the wave makes a round trip, so multiply and then divide by 2 for the one-way distance (10 cm is about 588 microseconds).

**(3) Out-of-range readings become 0 — Experiment 2 must exclude them**

```cpp
  // Measuring range 2~300 cm, set 0 if out of range
  if(distance < 2 || distance > 300){
    distance = 0;
  }
```

The module is specified for 2-300 cm; values outside that range (a phantom distance with no echo, or 0.5 cm against a wall) are not trustworthy, so the code reports 0. The avoidance program in Experiment 2 must exclude 0 before treating it as an obstacle, or an empty road will trigger avoidance.

#### **3.5 Experiment 2: Ultrasonic Obstacle Avoidance**

![](media/intro_04.jpg)

Ultrasound for eyes, a servo for a neck, motors for legs, and the dot matrix for a face — all four parts take the stage together for the first time: the car reads the road for itself and decides which way to go around. It follows a single line: anything within 15 cm ahead counts as an obstacle, so it stops, measures each side in turn, and heads toward whichever side is more open.

##### **3.5.1 Expected Behavior:**

After power-on, the pan-tilt returns to center, the dot matrix displays a heart and the car drives straight; each round prints **Distance ahead: XX cm** to the serial port:

1. **No obstacle** (distance > 15 cm): keep going straight, heart on the dot matrix.
2. **Obstacle ahead** (distance ≤ 15 cm): stop and flash the exclamation mark; swing the pan-tilt to one side, show the **look-left** icon and measure, then swing to the other side, show **look-right** and measure; compare the two distances, turn for 500 ms toward the side with more space, then recenter and carry straight on.

If the car steers around an obstacle in front instead of pushing against it, and the dot matrix state changes along with the actions, it is running correctly.

![](media/A4.gif)

![](media/C_04.png)

##### **3.5.2 Test Code:**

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
  // Pulse width 500~2500 µs corresponds to 0~180° (SG90 type)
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

##### **3.5.3 Flowchart:**

The main loop has a single chain of decisions: measure ahead first and keep going if there is room; if not, stop, look to each side, turn toward the wider one, then go back to measuring.

![](media/avoid_flow.png)

##### **3.5.4 Code Explanation:**

**(1) The servo needs its own timer**

```cpp
  // Dedicated servo timer to avoid conflict with motor PWM
  ESP32PWM::allocateTimer(0);
  myServo.setPeriodHertz(50);  // Servo 50 Hz
  // Pulse width 500~2500 µs corresponds to 0~180° (SG90 type)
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

The body is identical to Experiment 1 — pull low, 10 microsecond pulse, `pulseIn()`, multiply by 0.034 and divide by 2, out-of-range to 0 — so it is not repeated here. Wrapping it in a function lets the loop measure front, left and right with three calls; written inline, that would be three copies of the same code and you would forget to update one.

**(3) Check the front first; `> 0` filters invalid readings**

```cpp
  // Measure the distance ahead
  long distance = getDistance();

  Serial.print("Distance ahead: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance <= closeDistance) {
```

`closeDistance = 15` is the only threshold: above 15 cm the `else` branch drives forward, at or below it the car avoids. `distance > 0` blocks Experiment 1's convention that an out-of-range reading returns 0 — without it, an empty road looks like an obstacle and the car stops to look around. Real readings cannot fall below 2 cm, so this check never hides a genuinely close obstacle.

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

#### **3.6 Experiment 3: Ultrasonic Following**

![](media/intro_05.jpg)

Experiment 2 goes around an obstacle; this lesson flips that and makes it actively follow a person. Hold a hand 30 to 50 cm in front and it comes after you; 10 to 30 cm it waits; under 10 cm it backs away; take the hand away and it stops with a question mark on the dot matrix.

##### **3.6.1 Expected Behavior:**

Four gestures made in front of the car produce four kinds of feedback:

| Hand movement | Distance reading | Car behavior | dot matrix |
| --- | --- | --- | --- |
| Held above 30 cm (up to 50) | >30–50 | Follows forward | Heart |
| Held at 30 cm or closer (down to 10) | 10–30 | Stops | Smiley |
| Brought within 10 cm | Less than 10 | Backs up | Down arrow |
| Hand removed | 0 or above 50 | Stops | Question mark |

![](media/A5.gif)

If the car ignores your hand and shows a question mark instead of following, first check whether the two ultrasonic wires are swapped: with Trig and Echo reversed, the reading stays at 0 and the code treats it as an invalid reading and stops.

##### **3.6.2 Test Code:**

```cpp
// ===== Dot matrix display pins =====
#define CLK_Pin 9   // Clock, connect to dot matrix CLK
#define DIN_Pin 8   // Data, connect to dot matrix DIN

// ===== Ultrasonic pins =====
const int trigPin = 13;  // Trigger pin, connected to IO13
const int echoPin = 12;  // Echo pin, connected to IO12

// ===== Distance ranges (cm) =====
// Following is divided into ranges by three thresholds
const long safeDistance = 30;   // 30-50: following
const long closeDistance = 10;  // Less than 10: back up
const long maxDistance = 50;    // Greater than 50: target lost

// ===== Motor pins =====
#define MOTOR_AIN 38  // Left motor direction
#define MOTOR_AEN 21  // Left motor speed
#define MOTOR_BIN 40  // Right motor direction
#define MOTOR_BEN 41  // Right motor speed

// ===== Font bitmaps (16 columns x 8 rows) =====
// Heart: follow forward
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
  0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
};

// Smiley: distance OK, stop
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Down arrow: too close, back up
unsigned char arrow_down[] = {
  0x00, 0x00, 0x00, 0x00, 0x10, 0x30, 0x7e, 0xfe,
  0xfe, 0x7e, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00
};

// Question mark: target lost
unsigned char question_mark[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x02, 0x51,
  0x59, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

void setup() {
  Serial.begin(115200);
  Serial.println("Ultrasonic following started");

  // Initialize dot matrix pins and clear the display
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);

  pinMode(trigPin, OUTPUT);  // Trig output
  pinMode(echoPin, INPUT);   // Echo input

  // Direction pin output
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);

  // Speed pin PWM: 1 kHz, 8-bit
  ledcAttach(MOTOR_BEN, 1000, 8);
  ledcAttach(MOTOR_AEN, 1000, 8);

  // Stop and show smiley on power on
  stopMotor();
  matrix_display(smile);
}

void loop() {
  // Measure the distance ahead
  long distance = getDistance();

  Serial.print("Current distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > safeDistance && distance <= maxDistance) {
    // 30-50 cm: follow forward
    forward(150, 150);

  } else if (distance >= closeDistance && distance <= safeDistance) {
    // 10-30 cm: stop
    stopMotor();
    matrix_display(smile);

  } else if (distance < closeDistance && distance > 0) {
    // Less than 10 cm: back up
    // Differential left/right speed; the car drifts slightly when backing up
    back(105, 150);

  } else {
    // Greater than 50 cm or invalid reading: stop and show a question mark
    stopMotor();
    matrix_display(question_mark);
  }

  // Measure once every 100 ms
  delay(100);
}

// Measure distance, return centimeters
int getDistance() {
  long duration;  // Round-trip time (µs)
  int distance;   // Distance (cm)

  // Pull low first for a clean start level
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 10 µs HIGH pulse triggers the wave
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Echo HIGH width is the round-trip time
  duration = pulseIn(echoPin, HIGH);

  // Speed of sound 0.034 cm/µs, divide by 2 to remove the return trip
  distance = duration * 0.034 / 2;

  // Out of 2-300 cm range, set to 0
  if (distance < 2 || distance > 300) {
    distance = 0;
  }

  return distance;
}

// ===== Motor control =====

// Directly write left/right wheel PWM (0-255)
void setMotor(int rightSpeed, int leftSpeed) {
  ledcWrite(MOTOR_BEN, rightSpeed);
  ledcWrite(MOTOR_AEN, leftSpeed);
}

// Forward: direction pin HIGH and show heart
void forward(int rightSpeed, int leftSpeed) {
  matrix_display(heart);
  digitalWrite(MOTOR_BIN, HIGH);
  digitalWrite(MOTOR_AIN, HIGH);
  setMotor(rightSpeed, leftSpeed);
}

// Backward: direction pin LOW and show down arrow
void back(int rightSpeed, int leftSpeed) {
  matrix_display(arrow_down);
  digitalWrite(MOTOR_BIN, LOW);
  digitalWrite(MOTOR_AIN, LOW);
  setMotor(rightSpeed, leftSpeed);
}

// Stop: set speed to 0
void stopMotor() {
  setMotor(0, 0);
}

// ===== Dot matrix driver (software-simulated I2C) =====

// Write the 16-byte font bitmap into the dot matrix display buffer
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

// Start condition: falling edge of DIN while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is LOW, sample on rising edge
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

##### **3.6.3 Flowchart:**

The main loop is a single chain of decisions, with one set of actions for each range:

![](media/follow_flow.png)

##### **3.6.4 Code Explanation:**

**(1) Three thresholds define four zones**

```cpp
// ===== Distance ranges (cm) =====
// Following is divided into ranges by three thresholds
const long safeDistance = 30;   // 30-50: following
const long closeDistance = 10;  // Less than 10: back up
const long maxDistance = 50;    // Greater than 50: target lost
```

The three constants split distance into four behaviors: back up under 10 cm, stop at 10-30, follow at 30-50, and target lost above 50. Change one and you must re-check that the neighboring zones still meet.

**(2) Four branches — order matters, and 0 must be blocked**

```cpp
  if (distance > safeDistance && distance <= maxDistance) {
    // 30-50 cm: follow forward
    forward(150, 150);

  } else if (distance >= closeDistance && distance <= safeDistance) {
    // 10-30 cm: stop
    stopMotor();
    matrix_display(smile);

  } else if (distance < closeDistance && distance > 0) {
    // Less than 10 cm: back up
    // Differential left/right speed; the car drifts slightly when backing up
    back(105, 150);

  } else {
    // Greater than 50 cm or invalid reading: stop and show a question mark
    stopMotor();
    matrix_display(question_mark);
  }
```

`else if` chains short-circuit: once a condition matches, later ones are skipped, so the order cannot change. Both bounds are written out (`> 30` with `<= 30`), so 30 cm falls only in the stop zone. The third branch adds `distance > 0`: the ranging experiment returns 0 when there is no echo, and without this check the car treats 'no target' as 'too close' and backs up aggressively; with it, 0 falls into `else` and shows a question mark. `getDistance()` is identical to Experiment 1, so it is called directly.

**(3) The caller sets direction; setMotor() only writes PWM**

```cpp
// ===== Motor control =====

// Directly write left/right wheel PWM (0-255)
void setMotor(int rightSpeed, int leftSpeed) {
  ledcWrite(MOTOR_BEN, rightSpeed);
  ledcWrite(MOTOR_AEN, leftSpeed);
}
```

`setMotor()` writes two absolute values to PWM and never touches the direction pins, so its parameters must be positive (`ledcWrite()` overflows on negatives). Direction is set in `forward()` and `back()` by pulling the pins high or low; calling only `setMotor()` leaves the car running in whatever direction was last selected, a common debugging trap. Unlike lesson 2's `driveMotors()`, this version does not interpret signs.

**(4) Backing up with unequal speeds**

```cpp
  } else if (distance < closeDistance && distance > 0) {
    // Less than 10 cm: back up
    // Differential left/right speed; the car drifts slightly when backing up
    back(105, 150);
```

Right 105 and left 150 is deliberate: straight backup would run until the target is out of range and then stop abruptly; backing up at an angle gives a better chance of seeing the target again next cycle. Experiment 2 stops and looks left and right; this lesson backs off while drifting sideways — different ideas, both valid.

**(5) 100 ms keeps a zone from being skipped**

```cpp
  // Measure once every 100 ms
  delay(100);
```

Ten readings per second mean a target approaching at 1 m/s moves only 10 cm between readings, less than the narrowest zone, so the stop zone cannot be skipped. At 300 ms or more, a fast approach jumps from 'follow' straight to 'too close' and the stop zone never engages.

#### **3.7 Parameters:**

| Item | Parameter |
| --- | --- |
| Module | HC-SR04 ultrasonic module |
| Trig / Echo | IO13 / IO12 |
| Trigger pulse | 10 µs |
| Range | 2–300 cm, out of range returns 0 |
| pan-tilt servo | IO42, 50 Hz, 500–2500 µs for 0–180° |
| dot matrix | CLK = IO9, DIN = IO8 |

#### **3.8 Wiring:**

Shared ultrasonic wiring for all three experiments:

| Ultrasonic pin | Development board GPIO |
| --- | :---: |
| Trig | IO13 |
| Echo | IO12 |

Experiments 2 and 3 also use the pan-tilt servo and the motors, and both use the dot matrix:

| Module | Pin | Development board GPIO |
| --- | --- | :---: |
| pan-tilt servo (Exp. 2) | Signal | IO42 |
| Left motor (channel A, AIN/AEN) | Direction / speed | IO38 / IO21 |
| Right motor (channel B, BIN/BEN) | Direction / speed | IO40 / IO41 |
| dot matrix | CLK / DIN | IO9 / IO8 |

- ⚠️**Note**: the components in the wiring diagrams only illustrate the connections; you do not need to open the ultrasonic module's housing.

- ⚠️**Note**: the ESP32Servo library calls `ESP32PWM::allocateTimer(0)` to give the servo its own timer, avoiding a conflict with the motor PWM.

**Experiment 1:**

![](media/HC-SR04.png)

**Experiment 2:**

![](media/PRO4.png)

**Experiment 3:**

![](media/PRO5.png)

#### **3.9 Troubleshooting:**

##### **3.9.1 Experiment: Ultrasonic Distance Measurement**

(1) The value drops as your hand approaches and rises as it moves away, with fairly steady readings — distance measurement is working.

(2) The reading stays at 0: unplug the 4P connector and reseat it, checking it is not reversed and is pushed all the way in; if it is still 0, check whether Trig and Echo are swapped.

(3) The value jumps around: check whether something is in the way during a measurement cycle, or whether the surroundings are too noisy.

##### **3.9.2 Experiment: Ultrasonic Obstacle Avoidance**

(1) The pan-tilt turns but the reading is not straight to the side: you measured before the servo reached its position after `write(180)`. Those two `delay(300)` calls cannot be skipped — wait for the pan-tilt to settle before reading, and the direction will line up.

(2) While driving straight the nose stays crooked and the ultrasonic module looks off to an angle: you forgot `write(90)` to recenter after measuring left and right. Add that line after the distance comparison.

(3) The left/right decision is always backwards: first confirm how the servo is mounted — 180° should point to the car's left and 0° to its right, and the two distance variables are named on that premise. If the servo is mounted the other way round, or the pulse range passed to `attach()` has been changed so the midpoint shifts, the names no longer match the real directions and the side choice flips too. Lift the car off the ground and call `write(180)` manually to see which way the pan-tilt turns — quicker than reading the code.

##### **3.9.3 Experiment: Ultrasonic Following**

(1) The car does not react and the matrix shows a question mark: Trig and Echo are reversed, so the reading stays at 0 and the code treats it as invalid and stops. Swap the two signal wires in the 4P connector according to the wiring table.

(2) Your hand hovers around 30 cm and the car jerks between forward and stop: 30 cm is exactly the `safeDistance` boundary, so a reading that jitters around it switches the car between "follow" and "stop". Hold your hand steady, or filter the readings more heavily.

(3) The car keeps showing a question mark and won't move: the distance in the Serial Monitor is 0 or above 50 cm, and both fall into the final `else`. Put your hand between 10 and 50 cm and try again; to follow from further away, raise `maxDistance` to 60.

(4) The car always veers to one side when backing up: the left/right difference in `back(105, 150)` is deliberate, giving it an angle as it retreats. It's not a fault.
