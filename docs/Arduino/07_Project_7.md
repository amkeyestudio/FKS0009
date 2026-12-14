### Project 7: Line Tracking

#### **1. Introduction:**

Put the Mini Tracked Tank V4.0 on a black track, press reset, and let go: it completes a lap on its own, quick on the straights, easing the inner wheel back into line through gentle curves, and pivoting in place at a right-angle corner. Last lesson you only watched the five readings; now they actually drive the car, and even a lost line can be searched out.


#### **2. Parts List:**
Parts used in this lesson:

| Mini tracked tank robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel IIC line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

**⚠️This lesson adds no new parts — everything was already installed in Chapter 2, so there's nothing to remove. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Straight-line speed | 115 |
| Fine-adjustment speed | Inner wheel 85, outer wheel 115 |
| Sharp-turn speed | Inner wheel 45, outer wheel 125 |
| Spin-in-place speed | Inner wheel -95 (reverse), outer wheel 125 (forward) |
| Line-loss memory timeout | 1500 ms |
| Control period | 5 ms |
| Speed range | −255 to +255 (negative means reverse) |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| SDA (line tracking) | IO8 |
| SCL (line tracking) | IO9 |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

#### **5. Flowchart:**

The five-bit `state` value is the fork in the road for the whole program — look at this diagram before reading the `switch`:

![](media/track_car_flow.png)

#### **6. Test Code:**
```cpp
#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

#define OUTA P4  // Far left
#define OUTB P0  // Left
#define OUTC P1  // Center
#define OUTD P2  // Right
#define OUTE P3  // Far right

#define MOTOR_AIN 38  // Channel A direction
#define MOTOR_AEN 21  // Channel A PWM
#define MOTOR_BIN 40  // Channel B direction
#define MOTOR_BEN 41  // Channel B PWM

// ===== Line tracking speed =====
#define BASE_SPEED   115  // Base speed for straight travel
#define RECOVER_IN   95   // Inner wheel reverse speed during sharp turns
#define RECOVER_OUT  125  // Outer wheel forward speed during sharp turns

// ===== State memory =====
uint8_t lastDir = 0;            // 0 straight, 1 line on left, 2 line on right
unsigned long lostStartTime = 0;// Timestamp when the line was lost

// Left/right motor mapping: channel A drives the left wheel, channel B drives the right wheel
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }

  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);

  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);

  ledcAttach(MOTOR_BEN, 1000, 8);
  ledcAttach(MOTOR_AEN, 1000, 8);

  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  driveMotors(0, 0);
  delay(2000);
}

void loop() {
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  int A = !val.p4; // Far left
  int B = !val.p0; // Left
  int C = !val.p1; // Center
  int D = !val.p2; // Right
  int E = !val.p3; // Far right

  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;

  // Reset the lost-line timer as soon as a sensor is on the line
  if (state != 0b00000) {
    lostStartTime = 0;
  }

  switch (state) {
    // Centered, go straight
    case 0b00100:
    case 0b01110:
    case 0b11111:
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    // Slightly left of the line: reduce left wheel speed for fine adjustment
    case 0b01100: // B and C on the line
      driveMotors(85, BASE_SPEED); // Slow the left wheel to steer back onto the black line
      lastDir = 1;
      break;

    // Left of the line: major correction
    case 0b01000: // Only B on the line
    case 0b11100: // Sharp left turn
      driveMotors(45, RECOVER_OUT);
      lastDir = 1;
      break;

    // Far left: spin in place to the left
    case 0b11000:
    case 0b10000:
      driveMotors(-RECOVER_IN, RECOVER_OUT);
      lastDir = 1;
      break;

    // Slightly right of the line: reduce right wheel speed for fine adjustment
    case 0b00110: // C and D on the line
      driveMotors(BASE_SPEED, 85); // Slow the right wheel to steer back onto the black line
      lastDir = 2;
      break;

    // Right of the line: major correction
    case 0b00010: // Only D on the line
    case 0b00111: // Sharp right turn
      driveMotors(RECOVER_OUT, 45);
      lastDir = 2;
      break;

    // Far right: spin in place to the right
    case 0b00011:
    case 0b00001:
      driveMotors(RECOVER_OUT, -RECOVER_IN);
      lastDir = 2;
      break;

    // All sensors off the line: search in the remembered direction
    case 0b00000:
      if (lostStartTime == 0) {
        lostStartTime = millis(); // Record the moment the line was lost
      }
      // Search in the remembered direction within 1.5 s
      if (millis() - lostStartTime < 1500) {
        if (lastDir == 1) {
          driveMotors(-RECOVER_IN, RECOVER_OUT); // Line was on the left, turn left to find it
        } else if (lastDir == 2) {
          driveMotors(RECOVER_OUT, -RECOVER_IN); // Line was on the right, turn right to find it
        } else {
          driveMotors(0, 0); // Was going straight, stop
        }
      } else {
        // Timeout with no line found, stop
        driveMotors(0, 0);
      }
      break;

    default:
      break;
  }

  delay(5);
}
```

#### **7. Code Explanation:**

**(1) driveMotors() has the opposite parameter order from lesson 2**

```cpp
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);
```

Lesson 2 used `driveMotors(rightSpeed, leftSpeed)`; **this lesson puts the left wheel first**. The function bodies look almost identical, so copying one without checking the signature makes the car turn the wrong way — straight ahead is fine because both values match, but a turn goes the wrong direction.

**(2) Five channels packed into one byte**

```cpp
  int A = !val.p4; // Far left
  int B = !val.p0; // Left
  int C = !val.p1; // Center
  int D = !val.p2; // Right
  int E = !val.p3; // Far right

  uint8_t state = (A << 4) | (B << 3) | (C << 2) | (D << 1) | E;
```

After inversion, A (leftmost) through E (rightmost) are shifted into one byte, so 'which sensors see the line' becomes a number from 0 to 31 and `switch` branches on it directly. `0b00100` means only the middle sensor sees the line; `0b11000` means the two leftmost do.

**(3) Clear the lost-line timer whenever a sensor sees the line**

```cpp
  // Reset the lost-line timer as soon as a sensor is on the line
  if (state != 0b00000) {
    lostStartTime = 0;
  }
```

As soon as `state` is not zero, `lostStartTime` resets; only when all five go low does the timer start. The real direction memory is `lastDir`, written at the end of every `switch` branch and consulted when all sensors are off the line.

**(4) The larger the error, the stronger the correction**

```cpp
    // Centered, go straight
    case 0b00100:
    case 0b01110:
    case 0b11111:
      driveMotors(BASE_SPEED, BASE_SPEED);
      lastDir = 0;
      break;

    // Slightly left of the line: reduce left wheel speed for fine adjustment
    case 0b01100: // B and C on the line
      driveMotors(85, BASE_SPEED); // Slow the left wheel to steer back onto the black line
      lastDir = 1;
      break;

    // Left of the line: major correction
    case 0b01000: // Only B on the line
    case 0b11100: // Sharp left turn
      driveMotors(45, RECOVER_OUT);
      lastDir = 1;
      break;

    // Far left: spin in place to the left
    case 0b11000:
    case 0b10000:
      driveMotors(-RECOVER_IN, RECOVER_OUT);
      lastDir = 1;
      break;
```

Three 'centered' states (middle only, three middle, all five) collapse into straight driving. A small left deviation drops the left wheel from 115 to 85; more drops it to 45 and raises the right to 125; severe deviation reverses the left wheel at 95 while the right runs at 125, pivoting on the spot. A single fixed differential fails both ways: too small and you overshoot curves, too large and the car weaves on a straight line. The right-side groups mirror the left.

**(5) All five off line: follow the remembered direction for 1.5 s**

```cpp
    // All sensors off the line: search in the remembered direction
    case 0b00000:
      if (lostStartTime == 0) {
        lostStartTime = millis(); // Record the moment the line was lost
      }
      // Search in the remembered direction within 1.5 s
      if (millis() - lostStartTime < 1500) {
        if (lastDir == 1) {
          driveMotors(-RECOVER_IN, RECOVER_OUT); // Line was on the left, turn left to find it
        } else if (lastDir == 2) {
          driveMotors(RECOVER_OUT, -RECOVER_IN); // Line was on the right, turn right to find it
        } else {
          driveMotors(0, 0); // Was going straight, stop
        }
      } else {
        // Timeout with no line found, stop
        driveMotors(0, 0);
      }
      break;
```

Seams, reflections and a lifting nose all cause momentary all-zero readings; stopping instantly makes the car stutter. It keeps turning in the remembered direction for 1.5 s and only stops if the line is really gone. Too short and normal curves count as 'lost'; too long and the car spins far away before giving up.

#### **8. Expected Behavior:**

This lesson's code does not print anything to the Serial Monitor while running (there is no `Serial.print` in `setup()` or `loop()`, so the 5 ms rhythm is left entirely to the motors); simply observe the car following the line.

| Situation | Behavior |
| --- | --- |
| Centered on the line | Straight ahead at speed 115 |
| Gentle curve | Inner wheel slows, the body eases smoothly back onto the line |
| Right-angle turn | Inner wheel briefly reverses, the car pivots on the spot |
| Ran off the end of the line | Turns on the spot to search; if it finds the line within 1.5 s it carries on |
| Completely off the line | Stops after 1.5 s |

![](media/A7.gif)

#### **9. Troubleshooting:**

(1) The car weaves on straights: lower `BASE_SPEED` from 115, try 100 for example, and check that the sensors aren't too far off the ground — mounted high, the reflection is weak and the direction drifts.

(2) It cuts the inside and runs off on a gentle curve: raise `RECOVER_OUT` from 125 to 135; the faster outer wheel brings the body back onto the line.

(3) It pivots on a right-angle turn but can't complete it: raise `RECOVER_IN` from 95 to 110 for more power on the reversing side.

(4) The whole car turns the wrong way: first check whether the A and B motor wires are reversed — swapping the two motors' 2P plugs is enough, with no code change. If the wiring is fine, look at the two arguments of `driveMotors()`, which puts the left wheel first.

(5) After a corner the car spins aimlessly and can't find the line: when all five channels read 0 it searches for 1.5 seconds in the direction remembered in `lastDir`, then stops. If this section often loses the line, raise the search time from 1500 to 2000.
