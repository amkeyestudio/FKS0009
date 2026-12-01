### Project 5: Ultrasonic Following

#### **1. Introduction:**

![](media/intro_05.jpg)

The car in Lesson 4 goes around an obstacle; this lesson flips that and makes it actively follow a person. Hold a hand 30 to 50 cm in front and it comes after you; 10 to 30 cm it waits; under 10 cm it backs away; take the hand away and it stops with a question mark on the dot matrix.


#### **2. Parts List:**
Parts used in this lesson:

| Ultrasonic module ×1 | 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_06.png) | ![](../media/kit_04.png) |
| Mini tracked tank robot bottom assembly ×1 | ESP32-S3 development board ×1 |  |
| ![](../media/kit_02.png) | ![](../media/kit_03.png) |  |
> ⚠️ **These parts were already installed on the car in Chapter 2. This table is for reference only — do not remove and reinstall them. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Following range | 30–50 cm, move forward |
| Stop range | 10–30 cm, stop and show a smiley |
| Back-up range | Less than 10 cm, back up |
| Target lost | Greater than 50 cm or invalid reading, stop and show a question mark |
| Distance measurement period | 100 ms |
| Forward speed | 150 for each wheel |
| Back-up speed | Left wheel 150, right wheel 105 (the car drifts slightly when backing up) |
| Serial baud rate | 115200 |
| Dot matrix icons | Heart = following, smiley = stop, down arrow = back up, question mark = lost |

#### **4. Wiring:**

| Module | Pin | Controller GPIO |
| --- | --- | :---: |
| Ultrasonic | Trig | IO13 |
| Ultrasonic | Echo | IO12 |
| Dot matrix | CLK | IO9 |
| Dot matrix | DIN | IO8 |
| Left motor | AIN (direction) | IO38 |
| Left motor | AEN (speed) | IO21 |
| Right motor | BIN (direction) | IO40 |
| Right motor | BEN (speed) | IO41 |

> **Note**: The components in the wiring diagram are shown only to illustrate the connections. When wiring the car, you do not need to remove the ultrasonic module's housing.

![](media/PRO5.png)

#### **5. Flowchart:**

The main loop is a single chain of decisions, with one set of actions for each range:

![](media/follow_flow.png)

#### **6. Test Code:**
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

  // 0x8A: display on, maximum brightness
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

#### **7. Code Explanation:**

**(1) Three thresholds define four ranges**

```cpp
const long safeDistance = 30;   // 30-50: following
const long closeDistance = 10;  // Less than 10: back up
const long maxDistance = 50;    // Greater than 50: target lost
```

- Three numbers cut distance into four ranges: under 10 backs up, 10–30 stops, 30–50 follows, over 50 is target lost.
- The order of the numbers is the whole logic; change one and you must rethink whether neighbouring ranges still meet.

**(2) Distance measurement reuses Lesson 3**

```cpp
  // Measure the distance ahead
  long distance = getDistance();
```

- `getDistance()` sits at the top of `loop()` and runs once per cycle.
- Inside it is word-for-word Lesson 3: pull low → 10 µs pulse → `pulseIn()` → ×0.034÷2 → out of range set to 0.
- A return of 0 means the same thing: no echo or too close, both untrustworthy.

**(3) Four `if` checks, only one runs**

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

- `else if` links them into a chain: once an earlier condition matches, nothing below is read — **the order cannot change**. Put "under 10" first and it swallows part of the 30–50 range.
- Both bounds are written out (`> 30` paired with `<= 50`), so 30 lands only in the second range, never both.
- The final `else` covers two cases: over 50 cm, or **a reading of 0**. The third check adds `distance > 0` — without it, 0 satisfies `distance < closeDistance` and the car treats "no echo" as "too close" and jerks backward; with it, 0 falls to `else`: question mark, stand still.

**(4) `setMotor()` only writes PWM**

```cpp
void setMotor(int rightSpeed, int leftSpeed) {
  ledcWrite(MOTOR_BEN, rightSpeed);
  ledcWrite(MOTOR_AEN, leftSpeed);
}
```

- Low-level layer with one job: write two absolute values to PWM. It never touches a direction pin, so both arguments must be positive — `ledcWrite()` with a negative number overflows into a huge value.
- Unlike `driveMotors()` in Lesson 2, there is **no sign check** here; direction is decided above: `forward()` pulls both pins HIGH, `back()` pulls them LOW.

**(5) Direction pins set in `forward()` / `back()`**

```cpp
void forward(int rightSpeed, int leftSpeed) {
  matrix_display(heart);
  digitalWrite(MOTOR_BIN, HIGH);
  digitalWrite(MOTOR_AIN, HIGH);
  setMotor(rightSpeed, leftSpeed);
}

void back(int rightSpeed, int leftSpeed) {
  matrix_display(arrow_down);
  digitalWrite(MOTOR_BIN, LOW);
  digitalWrite(MOTOR_AIN, LOW);
  setMotor(rightSpeed, leftSpeed);
}
```

- Order is "direction first, then speed, swap the icon along the way."
- Both direction pins move together, so it can only go straight forward or straight back; this lesson has no turning.
- Calling only `setMotor()` while the direction pins still hold last cycle values makes the car run in the old direction — the most common debugging trap.

**(6) Different values when backing up**

```cpp
    back(105, 150);
```

- The differential isn't a typo. With equal speeds the car backs straight until the obstacle is out of sight, then stops abruptly.
- Right 105, left 150: the nose drifts sideways while retreating, so it comes away at an angle and is likelier to see a clear path next time.
- Lesson 4 avoided obstacles by "stop, look left, look right"; this lesson is "back away while veering." Both work.

**(7) The 100 ms beat**

```cpp
  delay(100);
```

- One cycle takes 100 ms, ten measurements per second.
- At 1 m/s a target moves only 10 cm between readings — smaller than the narrowest range (10 cm) — so it cannot skip a whole range.
- Push `delay` past 300 ms and a fast target jumps from "following" straight to "in your face", never stopping in the middle range.

#### **8. Expected Behavior:**

Four gestures made in front of the car produce four kinds of feedback:

| Hand movement | Distance reading | Car behavior | Dot matrix |
| --- | --- | --- | --- |
| Held at 30–50 cm | 30–50 | Follows forward | Heart |
| Held at 10–30 cm | 10–30 | Stops | Smiley |
| Brought within 10 cm | Less than 10 | Backs up | Down arrow |
| Hand removed | 0 or above 50 | Stops | Question mark |

![](media/A5.gif)

If the car surges forward as you move closer, first check whether the two ultrasonic wires are swapped: with Trig and Echo reversed, the reading stays at 0.

#### **9. Troubleshooting:**

(1) The closer your hand gets, the more the car lunges forward: Trig and Echo are reversed, so the reading is always 0. Swap the two signal wires in the 4P connector according to the wiring table.

(2) Your hand hovers around 30 cm and the car jerks between forward and stop: 30 cm is exactly the `safeDistance` boundary, so a reading that jitters around it switches the car between "follow" and "stop". Hold your hand steady, or filter the readings more heavily.

(3) The car keeps showing a question mark and won't move: the distance in the Serial Monitor is 0 or above 50 cm, and both fall into the final `else`. Put your hand between 10 and 50 cm and try again; to follow from further away, raise `maxDistance` to 60.

(4) The car always veers to one side when backing up: the left/right difference in `back(105, 150)` is deliberate, giving it an angle as it retreats. It's not a fault.
