### Lesson 15: TinyVision AI vision camera - Traffic Card Car

![](media/lesson_intro_09_6.jpg)

Hold a traffic card in front of the car and one glance tells it where to go: the straight card drives forward, the left card arcs left, the right card arcs right, and the U-turn card spins half a circle. Four cards, four actions — more intuitive than QR task cards because the arrows are printed right on them, so there is no code to memorize. As in Lesson 13, holding a card triggers only once; take it away and hold it up again to trigger another action. This experiment uses Mounting B with the lens facing forward.

#### **15.1 Expected Behavior:**

- **Mounting B:** the lens faces forward, same as Lesson 12. At power-on the pan-tilt levels itself to 90 degrees and stays there.

The four traffic cards used in this lesson **need to be printed by yourself**: print the four images below and cut them out (leave a white margin all round), then hold a card about 10-25 cm in front of the car to trigger it:

| ![](media/card_straight.png) | ![](media/card_left.png) |
| :---: | :---: |
| ![](media/card_right.png) | ![](media/card_uturn.png) |

| Card | Reply string | Action | Duration |
| --- | --- | --- | :---: |
| Straight | `STRAIGHT` | Both wheels forward at the same speed | 1000 ms |
| Left | `LEFT` | Left 50 / right 150, arc left | 1000 ms |
| Right | `RIGHT` | Left 150 / right 50, arc right | 1000 ms |
| U-turn | `UTURN` | Spin left about 180 degrees in place | 1500 ms |

A smiley appears on the dot matrix while a card is held, returning to the two eyes when it is removed. Targets other than these four cards do not drive the car. The 1500 ms U-turn duration is a reference value — floor friction differs from one surface to another, so tune `UTURN_TIME` if the turn falls short or overshoots.

![](media/P15.gif)

#### **15.2 Test Code:**

```cpp
#include <ESP32Servo.h>
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Pan-tilt servo =====
// Mounting B: camera on the pan-tilt, leveled to 90 degrees at startup so the lens faces forward
#define PAN_SERVO_PIN 42  // Pan-tilt servo
#define PAN_CENTER    90  // Straight ahead, camera level

// ===== Vision module serial port =====
// Development board RX <- module TX, development board TX -> module RX, common ground required
#define CAM_RX 18  // Development board RX pin
#define CAM_TX 17  // Development board TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Action parameters =====
#define SPEED_MOVE     150  // Forward speed
#define SPEED_TURN_OUT 150  // Outer wheel speed when turning
#define SPEED_TURN_IN   50  // Inner wheel speed when turning
#define SPEED_SPIN     150  // Turn-around speed
#define ACTION_TIME   1000  // Forward / turn duration in ms
#define UTURN_TIME    1500  // Turn-around duration in ms, fine-tune for your car

// ===== Debug switch =====
// 1 prints the recognized card name, 0 turns it off
#define DEBUG_OUT 1

// ===== Expression numbers =====
// Using numbers lets showFace() detect expression changes and avoid redundant display writes
#define FACE_EYES  0  // Standby: eyes
#define FACE_SMILE 1  // Card recognized: smiley

// 16 bytes correspond to 16 columns, each byte's 8 bits to 8 rows in a column, bit0 is the top row

// Standby: two square eyes, columns 4/5 and 10/11 lit on rows 2-4
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: shown when a card is recognized
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance
Servo panServo;               // Pan-tilt servo

// Name of the card last executed, to tell a held card from a new one
String lastCard = "";

// Current expression, -1 means not shown
int curFace = -1;

void setup() {
#if DEBUG_OUT
  // Debug serial port, not compiled when DEBUG_OUT is 0
  Serial.begin(115200);
#endif

  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  showFace(FACE_EYES);  // Show standby expression

  // Motor pins: direction pins as outputs, speed pins on PWM
  pinMode(MOTOR_BIN, OUTPUT);      // Right wheel direction
  pinMode(MOTOR_AIN, OUTPUT);      // Left wheel direction
  ledcAttach(MOTOR_BEN, 1000, 8);  // Right wheel PWM: 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);  // Left wheel PWM
  stopCar();                       // Stop at power-on

  // Pan-tilt: level the lens straight ahead at startup (Mounting B)
  ESP32PWM::allocateTimer(0);                 // Allocate LEDC timer
  panServo.setPeriodHertz(50);                // 50 Hz
  panServo.attach(PAN_SERVO_PIN, 500, 2500);  // IO42, 500-2500 us pulse width
  panServo.write(PAN_CENTER);                 // Level straight ahead
  delay(300);                                 // Wait for servo

  // Start the vision module in card recognition mode
  aiCam.begin();          // Open Serial2 and bind pins
  aiCam.setMode("card");  // Send MODE:CARD

  delay(1000);  // Wait for the mode switch to finish
}

// ===== Main loop =====
// Each round: read serial -> check for a new card -> act or stop
void loop() {
  aiCam.readSerial();  // Drain serial and update buffer

  String card = aiCam.getCard();  // Current card name, empty means no card

  // No card: clear lastCard to unlock, stop, and restore the standby expression
  if (card.length() == 0) {
    lastCard = "";          // Allow next card to trigger
    stopCar();              // Stop
    showFace(FACE_EYES);    // Standby expression
    delay(20);
    return;                 // End this round
  }

  // Same card still held: skip, do not repeat
  if (card == lastCard) {
    delay(20);
    return;
  }

  // New card: record first, then act, to avoid repeat triggers during the action
  lastCard = card;    // Record this card
  doTask(card);       // Run action, blocking until done
  aiCam.flushInput(); // Discard buffered old frames
  delay(20);
}

// ===== Task execution =====
// Four traffic cards each run one action, auto-stop when time is up
//   STRAIGHT forward: both wheels forward at the same speed
//   LEFT:   left 50 / right 150, arc left
//   RIGHT:  left 150 / right 50, arc right
//   UTURN:  spin left about 180 degrees in place
void doTask(String card) {
  showFace(FACE_SMILE);  // Show smiley

  // Convert to uppercase before comparing, tolerant of case in replies
  String key = card;
  key.trim();        // Trim whitespace
  key.toUpperCase(); // Uppercase

#if DEBUG_OUT
  Serial.print("Card recognized: ");
  Serial.println(key);
#endif

  if (key == "STRAIGHT") {
    goForward(SPEED_MOVE);                        // Forward: both wheels same speed
  } else if (key == "LEFT") {
    driveMotors(SPEED_TURN_IN, SPEED_TURN_OUT);   // Left slow, right fast, arc left
  } else if (key == "RIGHT") {
    driveMotors(SPEED_TURN_OUT, SPEED_TURN_IN);   // Left fast, right slow, arc right
  } else if (key == "UTURN") {
    spinLeft(SPEED_SPIN);                         // Spin left in place to turn around
  } else {
    return;  // Not a known card, do nothing
  }

  // Known card holds its action for the set duration, then stops
  delay(key == "UTURN" ? UTURN_TIME : ACTION_TIME);
  stopCar();  // Stop when time is up
}

// ===== Dot matrix display =====
// Only write to the display when the expression changes
// Each display write sends 20+ bytes over software I2C; frequent calls slow the main loop
void showFace(int face) {
  if (face == curFace) return;  // Unchanged
  curFace = face;               // Record expression

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}

// Write a 16-byte font pattern into the display memory
// Flow: write-data command -> start address -> send 16 bytes -> turn on display
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write-data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: start at address 0
  IIC_start();
  IIC_send(0xC0);

  // Write 16 columns in a row
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();

  // 0x8A: turn on display
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Start condition: DIN falls while CLK is HIGH
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is LOW, sample on the rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Clock LOW, set up data
    delayMicroseconds(3);

    // Send bits starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Clock HIGH, module samples
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right for next bit
  }
}

// Stop condition: DIN rises while CLK is HIGH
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

// ===== Motor driver =====
// Channel A drives the left wheel, channel B the right wheel
// leftSpeed goes to channel A, rightSpeed to channel B
// Clamp to +/-255 first, then use the absolute value as duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Clamp left
  rightSpeed = constrain(rightSpeed, -255, 255);  // Clamp right

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // HIGH: forward
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // LOW: reverse
    ledcWrite(MOTOR_BEN, -rightSpeed); // Absolute value; direction from direction pin
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // HIGH: forward
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // LOW: reverse
    ledcWrite(MOTOR_AEN, -leftSpeed); // Duty uses absolute value
  }
}

// Basic actions
// Single speed argument, both wheels get the same value
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Spin left in place
void stopCar()             { driveMotors(0, 0); }            // Stop: duty to zero
```

:::{admonition} Note
:class: note
**This project has three files**: `01_Card_Tasks.ino`, `AiCam.h`, and `AiCam.cpp`. The vision module's serial I/O and string parsing live in `AiCam.cpp`; keep all three files in the same folder or the sketch will not compile.
:::

#### **15.3 Flowchart:**

Each round does three things: read the card, decide whether it is new, and dispatch the matching action:

![](media/card_task_flow.png)

#### **15.4 Code Explanation:**

**(1) Level the lens first (Mounting B)**

```cpp
  // Pan-tilt: level the lens straight ahead at startup (Mounting B)
  ESP32PWM::allocateTimer(0);                 // Allocate LEDC timer
  panServo.setPeriodHertz(50);                // 50 Hz
  panServo.attach(PAN_SERVO_PIN, 500, 2500);  // IO42, pulse width 500-2500 us
  panServo.write(PAN_CENTER);                 // Turn straight ahead, camera level
  delay(300);                                 // Wait for the servo to settle
```

In Mounting B the module sits on the pan-tilt and the lens must face forward to see a card held in front of the car. At power-on `write(90)` turns the pan-tilt straight ahead and `delay(300)` waits for the servo to arrive — without the delay the module starts recognizing at an angle other than 90 degrees and a card held dead ahead may be missed. The UART wiring is identical for Mountings A and B, so changing orientation needs no rewiring.

**(2) No card unlocks, same card is skipped**

```cpp
  // No card: clear lastCard to unlock, stop, and restore the standby expression
  if (card.length() == 0) {
    lastCard = "";          // Allow the next card to trigger
    stopCar();              // Stop
    showFace(FACE_EYES);    // Standby expression
    delay(20);
    return;                 // End this round
  }

  // Same card still held: skip, do not repeat
  if (card == lastCard) {
    delay(20);
    return;
  }
```

The camera scans more than ten times a second, so the same card is read repeatedly. `lastCard` remembers which card was executed and skips identical content, so one action runs only once. **When the card is taken away, `lastCard` must be cleared** — otherwise putting it back yields the same string and never triggers. This differs from the QR cards in Lesson 13: there `lastQr` is not cleared on a blank frame, so taking a card away and showing it again does not retrigger; here `lastCard` is cleared, so removing and showing a card again triggers it once more. In the library's `AiCam.cpp`, the CARD branch clears no-card frames (`NONE` or an empty string) to empty, so an empty string from `getCard()` means no card is in view.

**(3) Record first, then act**

```cpp
  // New card: record first, then act, to avoid repeat triggers during the action
  lastCard = card;    // Record this card
  doTask(card);       // Run the action, blocking until it finishes
  aiCam.flushInput(); // Discard old frames buffered during the action
  delay(20);
```

Reversing the order causes repeat triggers: the longest `delay(1500)` inside `doTask()` blocks `loop()`, but the serial port keeps receiving and buffers the same card; when the action finishes and that old data is read, `lastCard` has not been set yet and the same card is treated as new. Recording `lastCard` before acting is like locking the door on the way in. After the action, `flushInput()` discards the old frames buffered meanwhile so the next round cannot read a stale card.

**(4) Four cards dispatch different actions and durations**

```cpp
  if (key == "STRAIGHT") {
    goForward(SPEED_MOVE);                        // Forward: both wheels forward at the same speed
  } else if (key == "LEFT") {
    driveMotors(SPEED_TURN_IN, SPEED_TURN_OUT);   // Left slow, right fast, arc left
  } else if (key == "RIGHT") {
    driveMotors(SPEED_TURN_OUT, SPEED_TURN_IN);   // Left fast, right slow, arc right
  } else if (key == "UTURN") {
    spinLeft(SPEED_SPIN);                         // Spin left in place to turn around
  } else {
    return;  // Not a known card, do nothing
  }

  // Known card holds its action for the set duration, then stops
  delay(key == "UTURN" ? UTURN_TIME : ACTION_TIME);
  stopCar();  // Stop when time is up
```

The card name is passed through `trim()` and `toUpperCase()` before comparison, tolerating a trailing newline or lowercase replies from the module. Left and right turn keep both wheels forward at different speeds, tracing an arc rather than spinning in place; the U-turn uses `spinLeft()` with one wheel reversed to rotate about 180 degrees. The U-turn has its own `UTURN_TIME` (1500 ms) while the other three use `ACTION_TIME` (1000 ms), because a half turn takes longer than a straight run. `stopCar()` runs at the end of every known card so a single command cannot drive the car forever. A card outside these four returns immediately, without even running `delay()`.

**(5) Differential drive, sign sets direction**

```cpp
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Clamp left
  rightSpeed = constrain(rightSpeed, -255, 255);  // Clamp right

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // HIGH: forward
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // LOW: reverse
    ledcWrite(MOTOR_BEN, -rightSpeed); // Absolute value; direction from direction pin
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // HIGH: forward
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // LOW: reverse
    ledcWrite(MOTOR_AEN, -leftSpeed); // Duty uses absolute value
  }
}
```

Channel A drives the left wheel and channel B the right wheel; the speed is signed — a positive value drives the direction pin HIGH, a negative value LOW, and the speed pin takes only the absolute value. Forward gives both wheels the same sign and value, an arc gives the same sign but different values, and a U-turn gives opposite signs. `constrain()` clamps to +/-255 first so the set value cannot exceed the PWM range. `goForward()`, `spinLeft()`, and `stopCar()` are all wrappers around `driveMotors()` that pass two wheel speeds.

#### **15.5 Troubleshooting:**

##### **15.5.1 Experiment: Traffic Card Car**

(1) **Holding a card triggers only once**: this is normal — deduplication is working. To trigger again, take the card away to clear the frame, then hold it up again.

(2) **Card not recognized**: too close (under 5 cm) the camera cannot focus, too far (over 30 cm) the card is too small — 10-25 cm works best. Keep the card face square to the lens, not tilted; backlighting or shadows also confuse the module, so let the light source shine from behind you onto the card.

(3) **U-turn falls short or overshoots**: the default `UTURN_TIME` of 1500 ms is a reference; floor friction and battery level both affect the actual angle. Increase it if the turn is short, decrease it if the car spins too far, and tune against your own car.

(4) **Lens cannot see the card**: first confirm the pan-tilt is level at 90 degrees — at power-on `setup()` calls `panServo.write(90)`; if the module is crooked, check the pan-tilt servo wiring (IO42) and the Mounting B installation photos in `B-2.png` and `B-3.png`. UART TX and RX must be crossed (module TX to development board IO18, module RX to development board IO17); wired TX-to-TX neither side receives, and the tell-tale sign is the serial monitor showing `sent -> MODE:CARD` with no response.

(5) **Will not compile**: make sure `01_Card_Tasks.ino`, `AiCam.h`, and `AiCam.cpp` are in the same folder; the pan-tilt servo needs `ESP32Servo.h`, so install that library in your build environment (skip this if an earlier experiment already installed it).
