### Lesson 9: AI Vision Module

#### **9.1 Introduction:**

![](media/lesson_intro_09.jpg)

Until now the car has felt its way with sound. From here it truly sees. The TinyVision camera on the pan-tilt has its own processor and returns a short fixed-format string instead of a picture — RED, LINE, FACE or QR. Four experiments, four superpowers: sort by colour (Experiment 1), follow a line by sight (Experiment 2), chase a face (Experiment 3), and read QR task cards (Experiment 4).

#### **9.2 Parts List:**

Parts used in this lesson:

| TinyVision AI vision camera ×1 | 9G servo (180°) ×2 | Large mechanical gripper (partially assembled) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_13.png) | ![](../media/kit_08.png) |
| 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The red and yellow building blocks used in this course need to be prepared by yourself!**

**Mounting A:**

![](media/A-1.png)

![](media/A-2.png)

![](media/A-3.png)

![](media/A-4.png)

![](media/IMG_9076.jpg)

![](media/A-6.png)

TX must cross over to RX: a serial link has one talker and one listener, so the transmitting pin on one end goes to the receiving pin on the other. Wired TX-to-TX, two transmitters drive against each other and both receivers float, so neither direction delivers data and every `setMode()` call fails. The tell-tale sign is the serial monitor showing `MODE:COLOR` sent with no response.

Experiments 3 and 4 switch to mounting B: the module stays on the pan-tilt and `setup()` turns the servo to 90° to level the lens, after which it no longer moves; the lens faces forward and you hold the target up to it. The UART wiring is identical for both mountings, so nothing needs rewiring when the orientation changes.

**Mounting B:**

![](media/A-1.png)

![](media/B-2.png)

![](media/IMG_9095.jpg)

![](media/B-3.png)



#### **9.3 Principle:**

![](media/principle_09_vision.svg)

Lesson 9 does not use a bare camera but a vision module with its own processing: camera, processor and screen on one board. Recognition happens inside the module; the controller only sends commands and reads results.

##### **9.3.1 Division of labour**

The controller does three things: pick a mode, send the command, parse the returned string. Image capture and recognition run on the module — the ESP32-S3 already handles the matrix, motors and servos, and adding image processing on top would drop it to single-digit frame rates.

The module has four algorithms, one command each: `color` returns `COLOR:RED`; `line` returns `LINE:offset,angle,valid`; `face` returns `FACE:x,y`; `qr` returns `QR:content`. Every reply is a fixed-format string that the controller splits on the colon. Colour mode is the most direct: pixels are classified by colour and the dominant one in the region is returned.

#### **9.4 Experiment 1: AI Vision Module: Color Tracking and Grabbing**

- **Mounting A:** the lens points down at the ground. Refit the module as shown in Section 9.9 before this experiment.

![](media/intro_17.jpg)

From this lesson on, the car can see colors. The little camera on the pan-tilt does not beam video back for the controller to analyze — it is a small computer in its own right, recognition is finished inside the module, and what comes back over serial is a short fixed-format string such as `COLOR:RED`. This lesson lets the car sort blocks by color.

##### **9.4.1 Expected Behavior:**

Set a red and a yellow block about 10–15 cm in front of the car on a flat surface, with the lens facing down (Mounting A). After power-on the pan-tilt levels off; the car approaches a red block and pushes it left, a yellow block and pushes it right. A correct run ends with each block on its own side. The GIF below shows one successful pass.

![](media/A17.gif)

##### **9.4.2 Test Code:**

```cpp
#include <ESP32Servo.h>
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Servo pins =====
#define CLAW_SERVO_PIN 11  // Claw servo on IO11
#define PAN_SERVO_PIN  42  // Pan-tilt servo on IO42

// ===== Vision module serial port =====
// Controller RX <- module TX, controller TX -> module RX, common ground required
#define CAM_RX 18  // Controller RX pin
#define CAM_TX 17  // Controller TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Speed =====
#define SPEED_RUN      180  // Straight-line delivery speed
#define SPEED_TURN     180  // Spot-turn speed
#define SPEED_APPROACH 150  // Approach speed (low)

// ===== Angles =====
#define CLAW_OPEN   125  // Open
#define CLAW_CLOSE   65  // Closed
#define PAN_CENTER   90  // Pan-tilt centered

// ===== Action durations (ms, fine-tune for field and voltage) =====
#define T_APPROACH 350  // Approach duration
#define T_TURN     600  // Duration for a 90-degree spot turn
#define T_DELIVER  800  // Delivery duration

// ===== Expression numbers =====
#define FACE_EYES   0  // Eyes: standby
#define FACE_SMILE  1  // Smiley: target recognized or delivery complete
#define FACE_HEART  2  // Heart: gripped

// Standby: two square eyes, columns 4/5 and 10/11 lit on rows 2-4
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: 16 bytes correspond to 16 columns, each byte's 8 bits to 8 rows per column
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Heart: same format as the smiley
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1C, 0x3E, 0x7C,
  0x7C, 0x3E, 0x1C, 0x08, 0x00, 0x00, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance
Servo clawServo;              // Gripper servo
Servo panServo;               // Pan-tilt servo

int curFace = -1;  // Current expression, -1 means not shown

void setup() {
  Serial.begin(115200);

  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  // Each servo uses a timer to avoid conflicts with motor PWM
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);

  // Pan-tilt: 50 Hz, pulse width 500-2500 µs
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);

  // Gripper: 50 Hz, pulse width 500-2500 µs
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);

  // Camera moves with pan-tilt, centers to face straight ahead
  panServo.write(PAN_CENTER);
  // Gripper open and on standby
  clawServo.write(CLAW_OPEN);

  // Motor pins
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();

  // Start the vision module in color recognition mode
  aiCam.begin();
  aiCam.setMode("color");

  // Show standby expression
  showFace(FACE_EYES);

  Serial.println("Color-tracking car ready, place a red or yellow block in front");
  delay(1000);  // Wait for servos to settle and module switch to complete
}

void loop() {
  aiCam.readSerial();  // Read the serial port each cycle

  String color = aiCam.getColor();  // Currently recognized color

  // No valid target or not red/yellow: stop and wait
  if (!aiCam.isColorValid() || (color != "RED" && color != "YELLOW")) {
    stopCar();
    showFace(FACE_EYES);  // Standby expression
    return;
  }

  Serial.print("Target recognized: ");
  Serial.println(color);

  showFace(FACE_SMILE);  // Show smiley
  aiCam.clearColor();    // Clear buffer to avoid repeated triggering

  pickAndDeliver(color);  // Run the pick-and-deliver sequence

  aiCam.flushInput();   // Discard data accumulated during the action
  aiCam.clearColor();   // Clear the buffer again
  showFace(FACE_EYES);  // Back to standby
  delay(2000);          // Cool down 2 s before searching for the next target
}

// ===== Pick and deliver =====
// Outbound: approach -> grip -> turn -> deliver -> release
// Return retraces the steps to the start in reverse order
void pickAndDeliver(String color) {
  // Outbound
  // 1. Approach at low speed
  Serial.println("1 Approaching");
  goForward(SPEED_APPROACH);
  delay(T_APPROACH);
  stopCar();

  // 2. Grip
  Serial.println("2 Gripping");
  clawServo.write(CLAW_CLOSE);
  delay(400);           // Wait for the servo to settle
  showFace(FACE_HEART); // Show heart

  // 3. Turn by color: red left, yellow right
  Serial.println("3 Turning to drop zone");
  if (color == "RED") {
    spinLeft(SPEED_TURN);  // Red: turn left
  } else {
    spinRight(SPEED_TURN);  // Yellow: turn right
  }
  delay(T_TURN);
  stopCar();

  // 4. Deliver
  Serial.println("4 Delivering");
  goForward(SPEED_RUN);
  delay(T_DELIVER);
  stopCar();

  // 5. Open gripper to unload
  Serial.println("5 Releasing");
  clawServo.write(CLAW_OPEN);
  delay(300);

  // Return
  // 6. Back to the turn point
  Serial.println("6 Backing to turn point");
  goBackward(SPEED_RUN);
  delay(T_DELIVER);
  stopCar();

  // 7. Straighten up
  Serial.println("7 Straightening");
  if (color == "RED") {
    spinRight(SPEED_TURN);  // Turn back in reverse
  } else {
    spinLeft(SPEED_TURN);  // Turn back in reverse
  }
  delay(T_TURN);
  stopCar();

  // 8. Back to the start
  Serial.println("8 Backing to start");
  goBackward(SPEED_APPROACH);
  delay(T_APPROACH);
  stopCar();

  showFace(FACE_SMILE);  // Show smiley
  Serial.println("Delivery complete, back at start");
}

// ===== Dot matrix display =====
// Only refresh the display when the expression changes
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else if (face == FACE_SMILE) {
    matrix_display(smile);  // Smiley
  } else {
    matrix_display(heart);  // Heart
  }
}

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
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right to get the next bit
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

// ===== Motor driver =====
// Channel A drives the left wheel, channel B drives the right wheel (channel A = left, channel B = right)
// leftSpeed goes to channel A, rightSpeed goes to channel B
// First limit to ±255, then take the absolute value for the duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Left wheel limit
  rightSpeed = constrain(rightSpeed, -255, 255);  // Right wheel limit

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // Pull HIGH: forward rotation
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Pull LOW: reverse rotation
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // Pull HIGH: forward rotation
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Pull LOW: reverse rotation
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }
}

// Basic actions
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: left wheel back, right wheel forward
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: left wheel forward, right wheel back
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle to zero
```

:::{admonition} Note
:class: note
**This lesson's project has three files**: `Color_Tracking.ino`, `AiCam.h`, and `AiCam.cpp`. All serial traffic and string parsing for the vision module live in `AiCam.cpp`; put all three files in the same folder — compilation fails if any is missing.
:::

##### **9.4.3 Flowchart:**

The eight actions after a color is recognized run in order, five on the outbound trip and three on the way back:

![](media/color_pick_flow.png)

##### **9.4.4 Code Explanation:**

**(1) The vision module only reports a color**

```cpp
// ===== Vision module serial port =====
// Controller RX <- module TX, controller TX -> module RX, common ground required
#define CAM_RX 18  // Controller RX pin
#define CAM_TX 17  // Controller TX pin
```

The control board receives on IO18 (wired to the module's TX) and transmits on IO17 (module RX) with a common ground. The module runs at 9600 baud and sends no image — it processes the frame internally and returns only 'what color it saw'. The board's job is to read a sentence and turn it into mechanical actions.

**(2) The three durations must be calibrated on the floor**

```cpp
// ===== Speed =====
#define SPEED_RUN      180  // Straight-line delivery speed
#define SPEED_TURN     180  // Spot-turn speed
#define SPEED_APPROACH 150  // Approach speed (low)

// ===== Angles =====
#define CLAW_OPEN   125  // Open
#define CLAW_CLOSE   65  // Closed
#define PAN_CENTER   90  // Pan-tilt centered

// ===== Action durations (ms, fine-tune for field and voltage) =====
#define T_APPROACH 350  // Approach duration
#define T_TURN     600  // Duration for a 90-degree spot turn
#define T_DELIVER  800  // Delivery duration
```

Approaching at 150 instead of 180 makes the 350 ms travel land more accurately; the three `T_` values are the answers to 'how far, how far around' for the whole lesson. They must be measured on the actual car: the same 600 ms turns 90 degrees with a full battery and perhaps 70 degrees when it is low. Stable angles need visual feedback — angle from what is seen, not from how long a motor ran.

**(3) No target means return immediately**

```cpp
void loop() {
  aiCam.readSerial();  // Read the serial port each cycle

  String color = aiCam.getColor();  // Currently recognized color

  // No valid target or not red/yellow: stop and wait
  if (!aiCam.isColorValid() || (color != "RED" && color != "YELLOW")) {
    stopCar();
    showFace(FACE_EYES);  // Standby expression
    return;
  }
```

`readSerial()` assembles characters into a complete line before parsing — a frame like `COLOR:RED` can span two `loop()` iterations because serial data arrives byte by byte. Two checks are needed: whether this frame parsed at all, and whether the color is red or yellow; checking only the first would make green and blue targets valid. Returning early keeps the main flow one level shallower instead of wrapping everything in an `if`.

**(4) Clear the serial buffer after the action**

```cpp
  aiCam.flushInput();   // Discard data accumulated during the action
  aiCam.clearColor();   // Clear the buffer again
  showFace(FACE_EYES);  // Back to standby
  delay(2000);          // Cool down 2 s before searching for the next target
```

During the several seconds of picking and delivering, the vision module keeps sending frames while the board reads none, so the UART buffer (256 bytes by default) overflows. On return the first data read is stale and very likely still contains `COLOR:RED` — the car grabs at empty air again. `flushInput()` discards the backlog and `clearColor()` resets the parsed flag, the same clearing done before the action. The 2 s cool-down is for the operator: time to remove the block or place the next one.

**(5) Red left, yellow right — the only content-dependent decision**

```cpp
  // 3. Turn by color: red left, yellow right
  Serial.println("3 Turning to drop zone");
  if (color == "RED") {
    spinLeft(SPEED_TURN);  // Red: turn left
  } else {
    spinRight(SPEED_TURN);  // Yellow: turn right
  }
  delay(T_TURN);
  stopCar();
```

The field rule sends red left and yellow right; the turn angle still comes from `T_TURN` milliseconds with no encoder. Delivery and the three-step return mirror the outbound path; with no encoder or ranging, distance is all timing, so after a few laps the car drifts. This lesson uses `delay()` throughout — during those seconds web, remote and sensor input are ignored; Lesson 8 already showed how a state machine avoids that blocking.

#### **9.5 Experiment 2: AI Vision Module: Camera Line Tracking**

- **Mounting A:** the lens points down at the ground, same as Experiment 1.



![](media/intro_18.jpg)

In Lesson 4 the car followed a line with five infrared sensors pressed to the floor. Now lift the eyes: a camera aimed at the ground sees the line further ahead than a ground-hugging probe can, so the car can start steering before it is on top of the line. This lesson keeps the line steady by working from the offset the camera reports.



##### **9.5.1 Expected Behavior:**

Lay a black track on a light floor and set the car on it with the lens facing down (Mounting A). After a few seconds the car follows the line through gentle curves and recovers when it briefly loses the line; a 1.5 s search that finds nothing ends in a stop and a sad face. Success means one full lap without leaving the track. The GIF below shows a typical run.

![](media/A18.gif)

Tune in this order:

1. **Tune KP first.** The code starts at `KP = 0.4`; set KD to 0 and adjust KP from there until the car follows the line but weaves through bends.
2. **Then add KD.** The code starts at `KD = 0.6`; adjust from there and watch whether the weaving settles. Too much KD makes the car shake — each correction is too violent, like a twitch.
3. **Tune speed last.** Raise `BASE_SPEED` from 130 to 150; if the car runs off at bends, the speed has exceeded what the field of view can cover — back it off.

Camera line tracking is far more sensitive to light than infrared. Floor reflections and shadow edges can both be mistaken for a line. Test under even incandescent light or natural daylight, not beside a window with strong glare.


##### **9.5.2 Test Code:**

```cpp
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Vision module serial port =====
// Controller RX <- module TX, controller TX -> module RX, common ground required
// Modify according to actual wiring
#define CAM_RX 18  // Controller RX pin
#define CAM_TX 17  // Controller TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Line-following parameters =====
#define BASE_SPEED   130  // Base straight-line speed
#define KP           0.4  // Proportional coefficient
#define KD           0.6  // Derivative coefficient, suppresses overshoot
#define TURN_MAX      90  // Maximum one-side correction
#define D_MAX         50  // Derivative term limit

// ===== Line loss and search =====
#define SEARCH_SPEED  90  // Line-search rotation speed
#define SEARCH_DEAD   15  // Line-search dead zone
#define LOST_TIMEOUT 600  // Line-search timeout (ms)

// ===== Valid flag =====
#define LINE_OK 5  // The module's third field being 5 means a line is detected

// ===== Expression numbers =====
#define FACE_EYES     0  // Standby: eyes
#define FACE_SMILE    1  // Following line: smiley
#define FACE_SURPRISE 2  // Searching for line: wide eyes
#define FACE_SAD      3  // Timeout: sad face

// 16 bytes correspond to 16 columns, each byte's 8 bits correspond to 8 rows in one column

// Standby: two square eyes
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: stable on the line
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// Wide eyes: searching for the line
unsigned char surprise[] = {
  0x00, 0x00, 0x00, 0x00, 0x3E, 0x3E, 0x00, 0xC0,
  0xC0, 0x00, 0x3E, 0x3E, 0x00, 0x00, 0x00, 0x00
};

// Sad face: line search timeout
unsigned char sad[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x08, 0x80, 0x40,
  0x40, 0x80, 0x08, 0x08, 0x00, 0x00, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance

int lastError = 0;            // Last error, determines search direction when line is lost
bool hasLast = false;         // Whether a previous error exists
unsigned long lostStart = 0;  // Time when line was lost, 0 means not lost
int curFace = -1;             // Current expression, -1 means not shown

void setup() {
  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  // Motor pins
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();                       // Stop on power on

  // Show standby expression
  showFace(FACE_EYES);

  // Start the vision module in line-following mode
  aiCam.begin();
  aiCam.setMode("line");

  delay(1000);  // Wait for the mode switch to complete
}

void loop() {
  aiCam.readSerial();  // Read the serial port each cycle

  int offset = aiCam.getLineOffset();  // Error: negative means left, positive means right
  int valid  = aiCam.getLineValid();   // Valid flag, 5 means line detected

  if (valid == LINE_OK) {
    // Line detected: PD calculation for differential speed
    lostStart = 0;         // Clear line-lost timer
    showFace(FACE_SMILE);  // Show smiley

    int error = offset;  // Current error

    // Derivative term: change in error, suppresses overshoot
    int dError = 0;
    if (hasLast) {
      dError = error - lastError;
      dError = constrain(dError, -D_MAX, D_MAX);  // Limit range
    }

    // Differential = P x error + D x change in error
    int correction = (int)(error * KP + dError * KD);

    // Limit the correction
    correction = constrain(correction, -TURN_MAX, TURN_MAX);

    // When correction is positive (to the right), left fast and right slow, nose turns right
    // Opposite when correction is negative
    driveMotors(BASE_SPEED + correction, BASE_SPEED - correction);

    lastError = error;  // Save the current error
    hasLast = true;
  } else {
    // No line detected: search in the direction of the last error
    if (lostStart == 0) {    // Line just lost
      lostStart = millis();  // Start timing
    }

    if (millis() - lostStart < LOST_TIMEOUT) {
      showFace(FACE_SURPRISE);  // Searching for line

      // Direction unknown within dead zone, stop
      if (lastError > SEARCH_DEAD) {
        driveMotors(SEARCH_SPEED, -SEARCH_SPEED);   // Line was on the right: search right
      } else if (lastError < -SEARCH_DEAD) {
        driveMotors(-SEARCH_SPEED, SEARCH_SPEED);   // Line was on the left: search left
      } else {
        stopCar();                                  // Direction unknown, stop
      }
    } else {
      showFace(FACE_SAD);  // Line-search timeout
      stopCar();           // Stop after losing the line
    }
  }

  delay(5);  // 5 ms per cycle
}

// ===== Dot matrix display =====
// Only refresh the display when the expression changes
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;

  if (face == FACE_EYES) {
    matrix_display(eyes);       // Standby
  } else if (face == FACE_SMILE) {
    matrix_display(smile);      // Smiley
  } else if (face == FACE_SURPRISE) {
    matrix_display(surprise);   // Wide eyes
  } else {
    matrix_display(sad);        // Sad face
  }
}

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
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right to get the next bit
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

// ===== Motor driver =====
// Channel A (38/21) drives the left wheel, channel B (40/41) the right wheel
// leftSpeed goes to channel A, rightSpeed to channel B; first limit to ±255, then take absolute value for duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Left wheel limit
  rightSpeed = constrain(rightSpeed, -255, 255);  // Right wheel limit

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // Pull HIGH: forward rotation
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Pull LOW: reverse rotation
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // Pull HIGH: forward rotation
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Pull LOW: reverse rotation
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }
}

// Basic actions
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: left wheel back, right wheel forward
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: left wheel forward, right wheel back
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle to zero
```

:::{admonition} Note
:class: note
**This lesson's project has three files**: `Camera_Line_Tracking.ino`, `AiCam.h`, and `AiCam.cpp`. All serial traffic and string parsing for the vision module live in `AiCam.cpp`; put all three files in the same folder — compilation fails if any is missing.
:::

##### **9.5.3 Flowchart:**


Having a line and not having one are two completely different paths; which one you enter is decided by the **valid flag**:

![](media/camera_line_flow.png)


##### **9.5.4 Code Explanation:**


**(1) offset has a value even when it is not trustworthy**

```cpp
void loop() {
  aiCam.readSerial();  // Read the serial port each cycle

  int offset = aiCam.getLineOffset();  // Error: negative means left, positive means right
  int valid  = aiCam.getLineValid();   // Valid flag, 5 means line detected

  if (valid == LINE_OK) {
```

`offset` is the line's horizontal deviation from the image center (negative left, positive right); `valid` says whether this frame actually saw a line. Both must be read and checked separately: when no line is visible the module still returns an offset, usually a leftover or zero. Judging by `offset` alone treats 'no line' as a line.

**(2) The derivative term needs a first-frame guard and a limit**

```cpp
    int error = offset;  // Current error

    // Derivative term: change in error, suppresses overshoot
    int dError = 0;
    if (hasLast) {
      dError = error - lastError;
      dError = constrain(dError, -D_MAX, D_MAX);  // Limit range
    }

    // Differential = P x error + D x change in error
    int correction = (int)(error * KP + dError * KD);
```

`lastError` starts at zero, so calculating `error - lastError` on frame one with an offset of -37 invents a -37 derivative and the car snaps sideways; `hasLast` skips the derivative until frame two. `D_MAX` limits jumps from the camera (say -10 to +40), which would otherwise blow up the correction. `KP` is 'how much to fix for a given error'; `KD` is 'ease off as the error closes'.

**(3) Clamp the correction so both wheels keep turning the same way**

```cpp
    // Limit the correction
    correction = constrain(correction, -TURN_MAX, TURN_MAX);

    // When correction is positive (to the right), left fast and right slow, nose turns right
    // Opposite when correction is negative
    driveMotors(BASE_SPEED + correction, BASE_SPEED - correction);

    lastError = error;  // Save the current error
    hasLast = true;
```

`error * KP + dError * KD` is a float and must be cast to `int` before PWM. `TURN_MAX 90` is the second clamp: with a base speed of 130, a correction above 130 makes one wheel reverse, which stalls a line-following car; limiting to +/-90 keeps each wheel between 40 and 220. With `offset` positive, the line is right of center and the car's nose is left, so adding to the left wheel and subtracting from the right turns it back. Storing `lastError` and setting `hasLast` prepares the next frame's derivative.

**(4) Lost line: search in the remembered direction**

```cpp
  } else {
    // No line detected: search in the direction of the last error
    if (lostStart == 0) {    // Line just lost
      lostStart = millis();  // Start timing
    }

    if (millis() - lostStart < LOST_TIMEOUT) {
      showFace(FACE_SURPRISE);  // Searching for line

      // Direction unknown within dead zone, stop
      if (lastError > SEARCH_DEAD) {
        driveMotors(SEARCH_SPEED, -SEARCH_SPEED);   // Line was on the right: search right
      } else if (lastError < -SEARCH_DEAD) {
        driveMotors(-SEARCH_SPEED, SEARCH_SPEED);   // Line was on the left: search left
      } else {
        stopCar();                                  // Direction unknown, stop
      }
```

When the camera loses the line, the code does not stop immediately: `lastError` remembers which side it was on and the car pivots that way (wheels in opposite directions) for up to `LOST_TIMEOUT` 600 ms. Inside `SEARCH_DEAD` (+/-15) the direction is too uncertain and blind turning makes things worse, so it stops. Failing to find the line after 600 ms stops the car and shows a sad face — much shorter than Lesson 4's 1500 ms because the camera sees the line from centimeters away and by then the car is already past the line's end.

**(5) 5 ms is the control period**

```cpp
  delay(5);  // 5 ms per cycle
}
```

`delay(5)` sets a 200 Hz loop: too long and the car cannot follow a curve, too short and CPU is wasted. `KP` and `KD` were tuned for this period — change it and the constants need re-tuning.


#### **9.6 Experiment 3: AI Vision Module: Face Following**

- **Mounting B:** the lens faces forward. Refit the module as shown in Section 9.9 before this experiment.

![](media/intro_19.jpg)

Stand in front of the car and it turns to look at you; step left and it turns left; walk away and it comes after you. Lesson 5 followed with ultrasound, which only knew the distance; with a camera it also knows which side of the frame you are on. This lesson turns the face coordinate into the speed difference between the two wheels.

##### **9.6.1 Expected Behavior:**

Stand about 30–50 cm in front of the car with the lens facing you (Mounting B) and wait for the dot matrix to settle. The car turns toward your face and follows when you step sideways; cover your face briefly and it keeps its heading for 300 ms before stopping. Success means it tracks you without jerking and stops when you leave. The GIF below shows a typical run.

-  **Note:** The tests for this project used an AI face image; when you test it yourself, a photo of your own face will be recognized too.

![](media/A19.gif)

##### **9.6.2 Test Code:**

```cpp
#include <ESP32Servo.h>
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Pan-tilt servo =====
#define PAN_SERVO_PIN 42  // Pan-tilt servo on IO42

// ===== Vision module serial port =====
// Controller RX <- module TX, controller TX -> module RX, common ground required
#define CAM_RX 18  // Controller RX pin
#define CAM_TX 17  // Controller TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Following parameters =====
#define PAN_CENTER     90  // Pan-tilt fixed facing straight ahead
#define FOLLOW_SPEED  100  // Forward speed while following
#define KP            0.5  // Proportional coefficient
#define TURN_MAX       80  // Maximum one-side correction
#define DEAD_ZONE       8  // Alignment dead zone
#define CALI_FRAMES    20  // Number of calibration frames
#define LOST_STOP     300  // Loss timeout (ms)

// ===== Debug switches =====
// 1 prints the calibrated center value, 0 silences it
#define DEBUG_OUT 1

// ===== Expression numbers =====
#define FACE_EYES  0  // No person: eyes
#define FACE_SMILE 1  // Person seen: smiley

// 16 bytes correspond to 16 columns, each byte's 8 bits correspond to 8 rows in one column

// Standby: two square eyes
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley: person seen
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance
Servo panServo;               // Pan-tilt servo

int centerX = -1;             // Calibrated center X, -1 means not done
long sumX = 0;                // Calibration accumulator
int caliCount = 0;            // Calibration frame counter
unsigned long lastSeen = 0;   // Last time a person was detected
int curFace = -1;             // Current expression, -1 means not shown

void setup() {
#if DEBUG_OUT
  Serial.begin(115200);
#endif

  // Pull both lines HIGH to set the bus idle
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  showFace(FACE_EYES);  // Show standby expression

  // Pan-tilt: 50 Hz, pulse width 500-2500 µs
  ESP32PWM::allocateTimer(0);
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);
  panServo.write(PAN_CENTER);  // Face straight ahead, no rotation in this lesson
  delay(500);

  // Motor pins
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();

  // Start the vision module in face detection mode
  aiCam.begin();
  aiCam.setMode("face");

  delay(500);  // Wait for the mode switch to complete
}

void loop() {
  aiCam.readSerial();  // Read the serial port each cycle

  if (!aiCam.isFaceValid()) {
    // No person detected: stop on timeout
    showFace(FACE_EYES);
    if (millis() - lastSeen > LOST_STOP) {
      stopCar();  // Stop on timeout
    }
    delay(20);
    return;
  }

  // Person detected
  lastSeen = millis();   // Refresh detection time
  showFace(FACE_SMILE);  // Show smiley

  int x = aiCam.getFaceX();  // Face center X

  // Calibrate straight ahead
  // The module's X range is unknown (0-100 or 0-320 pixels),
  // Instead average the first 20 frames, do not hardcode the center
  if (centerX < 0) {
    sumX += x;
    caliCount++;
    stopCar();  // Stop during calibration

    if (caliCount >= CALI_FRAMES) {
      centerX = (int)(sumX / caliCount);  // Average is the straight-ahead X
#if DEBUG_OUT
      Serial.print("Frame center locked: ");
      Serial.println(centerX);
#endif
    }

    delay(20);
    return;
  }

  // Follow
  int err = x - centerX;  // Error: positive means right, negative means left

  if (abs(err) <= DEAD_ZONE) {
    // Aligned: move straight forward
    goForward(FOLLOW_SPEED);
  } else {
    // Not aligned: turn with differential speed
    // When err is positive (person on the right), left fast and right slow
    int correction = constrain((int)(err * KP), -TURN_MAX, TURN_MAX);
    driveMotors(FOLLOW_SPEED + correction, FOLLOW_SPEED - correction);
  }

  delay(20);  // 20 ms per cycle
}

// ===== Dot matrix display =====
// Only refresh the display when the expression changes
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}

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
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right to get the next bit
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

// ===== Motor driver =====
// Channel A drives the left wheel, channel B drives the right wheel (channel A = left, channel B = right)
// leftSpeed goes to channel A, rightSpeed goes to channel B
// First limit to ±255, then take the absolute value for the duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Left wheel limit
  rightSpeed = constrain(rightSpeed, -255, 255);  // Right wheel limit

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // Pull HIGH: forward rotation
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Pull LOW: reverse rotation
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // Pull HIGH: forward rotation
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Pull LOW: reverse rotation
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }
}

// Basic actions
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: left wheel back, right wheel forward
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: left wheel forward, right wheel back
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle to zero
```

:::{admonition} Note
:class: note
**This lesson's project has three files**: `Face_Following.ino`, `AiCam.h`, and `AiCam.cpp`. All serial traffic and string parsing for the vision module live in `AiCam.cpp`; put all three files in the same folder — compilation fails if any is missing.
:::

##### **9.6.3 Flowchart:**

Calibrate for 20 frames at power-on; following begins only after calibration:

![](media/face_follow_flow.png)

##### **9.6.4 Code Explanation:**

**(1) Do not stop instantly when a face is lost**

```cpp
  if (!aiCam.isFaceValid()) {
    // No person detected: stop on timeout
    showFace(FACE_EYES);
    if (millis() - lastSeen > LOST_STOP) {
      stopCar();  // Stop on timeout
    }
    delay(20);
    return;
  }
```

Missing a face briefly is normal — the head turns or the light changes — and stopping instantly makes the car jerk forward in steps. A 300 ms grace period (about 15 frames at 50 Hz) filters nearly all of them; during that time no command is issued and the motors keep the previous speed. `showFace()` sits outside the timeout check, so the expression changes immediately, and `continue` ends this iteration before calibration or following. Use `millis()` for the elapsed time: it returns an `unsigned long`, so subtracting `lastSeen` from it stays correct even after the counter wraps.

**(2) Calibrate the center from the first 20 frames**

```cpp
  // Calibrate straight ahead
  // The module's X range is unknown (0-100 or 0-320 pixels),
  // Instead average the first 20 frames, do not hardcode the center
  if (centerX < 0) {
    sumX += x;
    caliCount++;
    stopCar();  // Stop during calibration

    if (caliCount >= CALI_FRAMES) {
      centerX = (int)(sumX / caliCount);  // Average is the straight-ahead X
#if DEBUG_OUT
      Serial.print("Frame center locked: ");
      Serial.println(centerX);
#endif
    }

    delay(20);
    return;
  }
```

Face X has no standard range — some firmware returns 0-100, others 0-320 pixels — so hard-coding the center breaks with a different module; the pan at 90 degrees is not necessarily the image center either. Have someone stand in front and average the first 20 frames, about 0.4 s, enough to filter single-frame jitter. `//` is integer division in Arduino C++; it truncates the fraction and is fine for a pixel coordinate. `centerX < 0` doubles as 'not calibrated yet'; during calibration the car stops and skips following.

**(3) Dead zone: stop nudging once aligned**

```cpp
  // Follow
  int err = x - centerX;  // Error: positive means right, negative means left

  if (abs(err) <= DEAD_ZONE) {
    // Aligned: move straight forward
    goForward(FOLLOW_SPEED);
```

Face coordinates jitter by about +/-3 pixels even when the person stands still; `DEAD_ZONE = 8` absorbs that noise so the car does not keep correcting left and right without actually moving. `abs(err) <= DEAD_ZONE` covers both sides in one check.

**(4) Differential and clamping**

```cpp
  } else {
    // Not aligned: turn with differential speed
    // When err is positive (person on the right), left fast and right slow
    int correction = constrain((int)(err * KP), -TURN_MAX, TURN_MAX);
    driveMotors(FOLLOW_SPEED + correction, FOLLOW_SPEED - correction);
  }
```

Positive `err` means the person is to the right and the nose is left, so speeding up the left wheel and slowing the right turns back. `TURN_MAX 80` leaves margin under the base speed of 100 — at 100 a correction would reverse a wheel — so the car curves rather than pivoting on the spot. `int()` truncates toward zero and slightly weakens the correction; raise `KP` instead of relying on rounding.

**(5) 50 Hz, and the difference from line tracking**

```cpp
  delay(20);  // 20 ms per cycle
}
```

20 ms per iteration is 50 Hz, close to the face detector's real frame rate; faster just rereads the same frame and wastes CPU, slower cannot follow a walking person. The skeleton matches Experiment 2 — read, validate, compute error, differential, delay — but a lost line is searched for because a line does not move, while a lost person must be stopped: chasing someone who walked away is unsafe.

#### **9.7 Experiment 4: AI Vision Module: QR Code Task Cards**

- **Mounting B:** the lens faces forward, same as Experiment 3.



![](media/intro_20.jpg)

Wave a card printed with a QR code in front of the car and one scan sends it forward for one second; show another and it curves off to the left. Four cards each hide one instruction — FORWARD, BACKWARD, LEFT, RIGHT. This lesson teaches the car to remember the card it just read and accept the next one only after that card is taken away.



##### **9.7.1 Expected Behavior:**

This lesson needs four task cards: print the four below and cut them out (leave a white margin all round, do not cut into the code), or display them on a phone or computer screen for the car to scan.

:::{admonition} Tip
:class: tip
Search for "QR code generator" online and a number of free tools are available. Use whichever you prefer to generate the QR images (keep each code within about 10 characters).
:::

| FORWARD | BACKWARD |
| --- | --- |
| ![](media/qr_forward.png) | ![](media/qr_backward.png) |
| LEFT | RIGHT |
| ![](media/qr_left.png) | ![](media/qr_right.png) |

| Card | Byte count | Action |
| --- | :---: | --- |
| `FORWARD` | 7 | Both wheels forward at the same speed for 1 s |
| `BACKWARD` | 8 | Both wheels reverse at the same speed for 1 s |
| `LEFT` | 4 | Left slow, right fast, arc left for 1 s |
| `RIGHT` | 5 | Left fast, right slow, arc right for 1 s |

![](media/A20-1.gif)

![](media/A20-2.gif)


##### **9.7.2 Test Code:**

```cpp
#include <ESP32Servo.h>
#include "AiCam.h"  // Vision module driver

// ===== Motor pins =====
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// ===== Pan-tilt servo =====
// Camera and ultrasonic module share a housing on the pan-tilt; this servo changes their direction
#define PAN_SERVO_PIN 42  // Pan-tilt servo
#define PAN_CENTER    90  // Straight ahead, camera level

// ===== Vision module serial port =====
// Controller RX <- module TX, controller TX -> module RX, common ground required
#define CAM_RX 18  // Controller RX pin
#define CAM_TX 17  // Controller TX pin

// ===== Dot matrix pins =====
#define CLK_Pin 9  // Clock, connect to module CLK
#define DIN_Pin 8  // Data, connect to module DIN

// ===== Task parameters =====
// Straight 150: below about 70 there is a startup dead zone, 150 gives a reliable start
#define SPEED_MOVE     150  // Forward / backward speed

// Turning uses different speeds on the two sides rather than reversing: reversing only spins in place, while this lesson needs to turn while moving
#define SPEED_TURN_OUT 150  // Outer wheel speed when turning
#define SPEED_TURN_IN   50  // Inner wheel speed when turning

// Action duration per card, determines travel distance
#define ACTION_TIME   1000  // Auto-stop when time is up

// ===== Debug switches =====
// 1 prints scanned content and byte count, 0 turns it off
#define DEBUG_OUT 1

// ===== Expression numbers =====
// Using numbers makes it easy for showFace() to detect expression changes and avoid redundant display writes
#define FACE_EYES  0  // Standby: eyes
#define FACE_SMILE 1  // Card recognized: smiley

// 16 bytes correspond to 16 columns, each byte's 8 bits to 8 rows in a column, bit0 is the top row

// Standby: two square eyes, columns 4/5 and 10/11 lit on rows 2-4
unsigned char eyes[] = {
  0x00, 0x00, 0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00,
  0x00, 0x00, 0x1C, 0x1C, 0x00, 0x00, 0x00, 0x00
};

// Smiley
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40,
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance
Servo panServo;               // Pan-tilt servo

// Content of the last card executed, to distinguish a held card from a new one
String lastQr = "";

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

  // Motor pins
  pinMode(MOTOR_BIN, OUTPUT);      // Right wheel direction
  pinMode(MOTOR_AIN, OUTPUT);      // Left wheel direction
  ledcAttach(MOTOR_BEN, 1000, 8);  // Right wheel PWM: 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);  // Left wheel PWM
  stopCar();                       // Stop on power on

  // Pan-tilt: point the camera straight ahead on power on
  ESP32PWM::allocateTimer(0);                 // Allocate an LEDC timer
  panServo.setPeriodHertz(50);                // 50 Hz
  panServo.attach(PAN_SERVO_PIN, 500, 2500);  // IO42, pulse width 500-2500 µs
  panServo.write(PAN_CENTER);                 // Turn to straight ahead
  delay(300);                                 // Wait for the servo to settle

  // Start the vision module in QR code mode
  aiCam.begin();          // Open Serial2 and bind pins
  aiCam.setMode("qr");    // Send MODE:QR

  delay(1000);  // Wait for mode switch to finish, avoid reading stray data during switching
}

// ===== Main loop =====
// Each cycle: read serial -> check for a new card -> execute or stop
void loop() {
  aiCam.readSerial();  // Read the serial port and update the buffer

  String qr = aiCam.getQrCode();  // Current QR code content, empty means no card

#if DEBUG_OUT
  // Print the raw content and byte count when content changes
  // The four cards are 7 / 8 / 4 / 5 bytes respectively
  static String lastPrinted = "";        // static persists across cycles
  if (qr.length() > 0 && qr != lastPrinted) {
    lastPrinted = qr;
    Serial.print("QR code scanned: ");
    Serial.print(qr);
    Serial.print("  Byte count ");
    Serial.println(qr.length());
  }
#endif

  // No card
  // Clear lastQr to release the lock
  if (qr.length() == 0) {
    lastQr = "";          // Allow the next card to trigger
    stopCar();            // Stop the car
    showFace(FACE_EYES);  // Standby expression
    delay(20);
    return;               // End this cycle
  }

  // Same card not removed
  // Skip, do not execute again
  if (qr == lastQr) {
    delay(20);
    return;
  }

  // New card
  // Record before executing to avoid repeated triggering during execution
  lastQr = qr;    // Record this card
  doTask(qr);     // Execute action, blocks internally for 1 s

  delay(20);
}

// ===== Task execution =====
// Each of the four cards runs an action and stops automatically when time is up
//   FORWARD  both wheels forward at the same speed
//   BACKWARD both wheels reverse at the same speed
//   LEFT     left 50 / right 150, arc to the left
//   RIGHT    left 150 / right 50, arc to the right
void doTask(String qr) {
  showFace(FACE_SMILE);  // Show smiley

  // Convert to uppercase before comparing
  String key = qr;
  key.trim();        // Remove leading and trailing whitespace
  key.toUpperCase(); // Convert to uppercase

  bool known = true;  // Whether it is a known card

  if (key == "FORWARD") {
    goForward(SPEED_MOVE);                        // Both wheels forward at the same speed
  } else if (key == "BACKWARD") {
    goBackward(SPEED_MOVE);                       // Both wheels reverse at the same speed
  } else if (key == "LEFT") {
    driveMotors(SPEED_TURN_IN, SPEED_TURN_OUT);   // Left slow, right fast, arc to the left
  } else if (key == "RIGHT") {
    driveMotors(SPEED_TURN_OUT, SPEED_TURN_IN);   // Left fast, right slow, arc to the right
  } else {
    known = false;  // Not one of the four cards, no action
  }

  // Drive motors only for known cards
  if (known) {
    delay(ACTION_TIME);  // Run for the full set duration
    stopCar();           // Stop when time is up
  }
}

// ===== Dot matrix display =====
// Only refresh the display when the expression changes
// Writing the display needs over 20 bytes of software I2C; frequent calls slow the main loop
void showFace(int face) {
  if (face == curFace) return;  // Expression unchanged
  curFace = face;               // Record the current expression

  if (face == FACE_EYES) {
    matrix_display(eyes);   // Standby
  } else {
    matrix_display(smile);  // Smiley
  }
}

// Write the 16-byte font bitmap into the dot matrix display buffer
// Sequence: write data command -> start address -> send 16 bytes -> turn display on
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write data mode, auto-increment address
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: start address 0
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
    digitalWrite(CLK_Pin, LOW);  // Pull clock LOW to prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock HIGH for the module to sample
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right to get the next bit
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

// ===== Motor driver =====
// Channel A drives the left wheel, channel B drives the right wheel (channel A = left, channel B = right)
// leftSpeed goes to channel A, rightSpeed goes to channel B
// First limit to ±255, then take the absolute value for the duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Left wheel limit
  rightSpeed = constrain(rightSpeed, -255, 255);  // Right wheel limit

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // Pull HIGH: forward rotation
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Pull LOW: reverse rotation
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value, direction set by direction pin
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // Pull HIGH: forward rotation
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Pull LOW: reverse rotation
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value of duty cycle
  }
}

// Basic actions
// Single speed parameter, same value for both wheels
void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: spin in place
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: spin in place
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle to zero
```

:::{admonition} Note
:class: note
**This lesson's project has three files**: `QR_Code_Tasks.ino`, `AiCam.h`, and `AiCam.cpp`. All serial traffic and string parsing for the vision module live in `AiCam.cpp`; put all three files in the same folder — compilation fails if any is missing.
:::

##### **9.7.3 Flowchart:**


Each round does only three things: read the card, decide whether it is a new one, and execute:

![](media/qr_task_flow.png)


##### **9.7.4 Code Explanation:**


**(1) Debug print: show the text and its byte count**

```cpp
#if DEBUG_OUT
  // Print the raw content and byte count when content changes
  // The four cards are 7 / 8 / 4 / 5 bytes respectively
  static String lastPrinted = "";        // static persists across cycles
  if (qr.length() > 0 && qr != lastPrinted) {
    lastPrinted = qr;
    Serial.print("QR code scanned: ");
    Serial.print(qr);
    Serial.print("  Byte count ");
    Serial.println(qr.length());
  }
#endif
```

Printing the byte count distinguishes two cases that look the same: correct content with a stray trailing newline (one byte longer) and genuinely wrong content — without the number, a hidden `\r` is almost invisible in the printed text. `qr.length()` counts bytes, so the four English cards come out 7 / 8 / 4 / 5; a card with Chinese counts more bytes than characters, because each character takes several bytes.

**(2) No card unlocks; the same card is skipped**

```cpp
  // No card
  // Clear lastQr to release the lock
  if (qr.length() == 0) {
    lastQr = "";          // Allow the next card to trigger
    stopCar();            // Stop the car
    showFace(FACE_EYES);  // Standby expression
    delay(20);
    return;               // End this cycle
  }

  // Same card not removed
  // Skip, do not execute again
  if (qr == lastQr) {
    delay(20);
    return;
  }
```

The camera scans more than ten times a second, so one card is read repeatedly; `lastQr` remembers the last executed content and identical content is skipped so an action runs once. **Clearing `lastQr` when the card is removed is mandatory** — bring the same card back and it would never trigger again. The `delay(20)` before each `continue` matters too: without it `loop()` spins tens of thousands of times per second, eating CPU and starving the vision module's serial data.

**(3) Record first, then execute**

```cpp
  // New card
  // Record before executing to avoid repeated triggering during execution
  lastQr = qr;    // Record this card
  doTask(qr);     // Execute action, blocks internally for 1 s

  delay(20);
```

Reverse the order and the action fires repeatedly: `doTask()` blocks for `ACTION_TIME` (1 s) while the serial port keeps receiving, so its buffer fills with the same card. If `lastQr` is written only after `doTask()` returns, the next iteration still sees a new card and executes again. Recording first is like locking the door on the way in.

**(4) Clean before comparing; unknown cards do nothing**

```cpp
  // Convert to uppercase before comparing
  String key = qr;
  key.trim();        // Remove leading and trailing whitespace
  key.toUpperCase(); // Convert to uppercase
```

Cards store uppercase English such as `FORWARD`, but generation tools and paste operations can add whitespace or newlines; the code calls `trim()` to remove them and `toUpperCase()` to normalize case. The code works on a copy `key` and leaves `qr` untouched, so `lastQr` stores exactly what the module returned — useful when investigating a stray trailing space. Cards must be in English: the module outputs ASCII and Chinese becomes multi-byte, making `trim()`, `toUpperCase()` and `==` unreliable. An unknown card returns immediately, before the timed delay and `stopCar()` — otherwise a card nobody recognizes would drive for a full second, as if it were a real command.

**(5) Turn by drawing an arc; drive for a fixed time**

```cpp
  bool known = true;  // Whether it is a known card

  if (key == "FORWARD") {
    goForward(SPEED_MOVE);                        // Both wheels forward at the same speed
  } else if (key == "BACKWARD") {
    goBackward(SPEED_MOVE);                       // Both wheels reverse at the same speed
  } else if (key == "LEFT") {
    driveMotors(SPEED_TURN_IN, SPEED_TURN_OUT);   // Left slow, right fast, arc to the left
  } else if (key == "RIGHT") {
    driveMotors(SPEED_TURN_OUT, SPEED_TURN_IN);   // Left fast, right slow, arc to the right
  } else {
    known = false;  // Not one of the four cards, no action
  }

  // Drive motors only for known cards
  if (known) {
    delay(ACTION_TIME);  // Run for the full set duration
    stopCar();           // Stop when time is up
  }
```

Inner 50 and outer 150 are **both positive and merely different**, producing an arc rather than a pivot; pivoting in place in a narrow space tends to throw the car off course. Set `SPEED_TURN_IN` negative if you really want a spin. Every card runs for `ACTION_TIME` and then stops, so one command cannot drive forever.


#### **9.8 Parameters:**

| Item | Parameter |
| --- | --- |
| Module | TinyVision AI camera |
| Link | hardware serial 2, 9600 8N1 |
| Controller RX / TX | IO18 / IO17 |
| Modes | `color` / `line` / `face` / `qr` |
| Replies | `COLOR:name` / `LINE:offset,angle,valid` / `FACE:x,y` / `QR:content` |
| Card payload | `FORWARD` / `BACKWARD` / `LEFT` / `RIGHT` |
| Pan angle | 90° (fixed during follow) |

#### **9.9 Wiring:**

The modules in the four experiments of this lesson all sit on the pan-tilt and turn with the servo; only the lens direction changes. Experiments 1 and 2 use mounting A with the lens facing the floor; experiments 3 and 4 use mounting B with the lens facing forward. Re-mount the module following the assembly chapter when you switch, and the UART cable stays on the right-hand header of the expansion board — it does not need rewiring when the orientation changes.

| Vision module | Controller | Note |
| --- | :---: | --- |
| TX | IO18 | module sends, controller receives |
| RX | IO17 | controller sends, module receives |
| VCC | 5V | module power |
| GND | GND | common ground required |

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| Dot matrix CLK / DIN | IO9 / IO8 |
| Pan-tilt servo | IO42 |
| Gripper servo | IO11 |

#### **9.10 Troubleshooting:**

##### **9.10.1 Experiment: AI Vision Module: Color Tracking and Grabbing**

(1) It keeps printing "Target recognized" but the car does not move — check whether `T_APPROACH` was changed to 0, or whether low battery voltage leaves the motors too weak to drive.

(2) Grabbing at air — the 350 ms of `T_APPROACH` depends on floor friction; on a carpet increase it to 500 ms. This is an inherent flaw of fixed-length actions; for stability add an ultrasonic closed loop.

(3) Wrong color recognized — the module is sensitive to lighting, and under warm light yellow is often read as red. Switch to white light or test in natural daylight.

##### **9.10.2 Experiment: AI Vision Module: Camera Line Tracking**

(1) Not a single line on the Serial Monitor: check the wiring first. The vision module's TX goes to controller IO18 and RX to IO17 — the two must cross; the baud rate is 9600, and a mismatch gives either garbage or nothing at all.

(2) The car weaves through bends: tune `KP` and `KD`. Currently `KP = 0.4` and `KD = 0.6`; hold KD fixed and lower KP until the car can follow the line, then add KD to settle the oscillation. Too much KD makes the car shudder.

(3) Losing the line constantly and searching forever: check `SEARCH_DEAD = 15`, `SEARCH_SPEED = 90`, and `LOST_TIMEOUT = 600`. Too small a dead zone makes it search back and forth; too short a timeout stops it outright. Floor reflections or shadow edges are also often read as a line — switch to even white light and test again.

(4) The car always drifts to one side and nothing fixes it: the camera is mounted crooked, or the center value from the module does not match the actual frame center. Straighten the car, look at a straight line and check whether `offset` is close to 0; if it is far off, adjust the module's mounting angle slightly.

##### **9.10.3 Experiment: AI Vision Module: Face Following**

(1) The car follows too eagerly and weaves: lower `KP` from 0.5 to 0.3, or raise `DEAD_ZONE` from 8 to 15.

(2) The car is sluggish and only moves after the person has gone: raise `KP` to 0.8, or increase `FOLLOW_SPEED` from 100 to 130.

(3) Do not skip calibration: stand still in front of the lens and wait for **Frame center locked** before moving. If you move around during calibration the center value is skewed, and the car will keep looking at you sideways.

##### **9.10.4 Experiment: AI Vision Module: QR Code Task Cards**

(1) The car only moves once while you hold the card still — that is normal, the de-duplication is working. To trigger it again, take the card away so the view is empty, then hold it back up.

(2) Distance: too close (under 5 cm) and the camera cannot focus; too far (over 30 cm) and the code is too small. Between 10 and 25 cm is the most reliable range.

(3) Lighting: a QR code is black-and-white contrast, so backlighting or shadows make it unreadable. Let the light source shine from behind you onto the card.

(4) Content: use plain English letters. The code already calls `trim()` and `toUpperCase()` on the scanned text, so a leading/trailing space or lowercase `forward` is handled automatically. What still fails is a wrong letter, an internal space, or punctuation such as `Forward!` — scan your printed card with a phone to confirm it reads `FORWARD`.
