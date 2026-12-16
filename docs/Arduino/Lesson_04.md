### Lesson 4: Line Following

#### **4.1 Introduction:**

![](media/lesson_intro_04.jpg)

Give the car a black line and it will drive the whole course by itself. The secret is five downward-looking eyes under the chassis. Experiment 1 prints their readings to the serial port so you can watch black and white turn into 0s and 1s; Experiment 2 lets the car run on its own — it can even pivot through a right-angle turn.

#### **4.2 Parts List:**

Parts used in this lesson:

| Mini tracked tank robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel IIC line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

⚠️ **This sensor was already fixed in place and wired when the chassis was assembled in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**

#### **4.3 Principle:**

![](media/principle_04_tracking.svg)

The tracking sensor judges the ground by reflected light: an emitter shines infrared at the floor and a receiver measures how much bounces back. White paper reflects strongly, black line weakly, and a comparator inside the module turns that difference into a logic level.

##### **4.3.1 Five sensors in a row**

Five sensors sit side by side under the chassis, labelled A to E from left to right. Over black line the output goes low; the code inverts it, so a 1 means that channel sees the line.

The five channels hang off a PCF8574 and are read back as 8 bits in one I2C transaction. The order is not P0–P4: the leftmost sensor is on P4, the other four on P0–P3.

| Reading A B C D E | Line under | Action in code |
| --- | --- | --- |
| 0 0 1 0 0 | centre | straight |
| 0 1 1 0 0 | slightly left | gentle left trim |
| 0 1 0 0 0 | left | turn left |
| 1 1 0 0 0, 1 0 0 0 0 | far left | hard left, up to a pivot |
| 0 0 1 1 0 | slightly right | gentle right trim |
| 0 0 0 1 0 | right | turn right |
| 0 0 0 1 1, 0 0 0 0 1 | far right | hard right, up to a pivot |
| 0 0 0 0 0 | none | lost, search in the last direction |

The further out the sensor that sees the line, the larger the deviation and the harder the correction. The three speed levels in Experiment 2 are chosen from this table.

#### **4.4 Experiment 1: Line-Tracking Sensor**


Turn the Mini Tracked Tank V4.0 over and you'll find five small black blocks along the side that faces the ground, each hiding a pair of infrared tubes: one shines down, the other watches the light that bounces back — white reflects, black swallows it. No driving yet: just print the five channels to the serial port and watch black and white become 0s and 1s.



##### **4.4.1 Expected Behavior:**


After power-on the Serial Monitor prints a line every 200 ms; the five numbers correspond to the five sensors from left to right:

```text
A:0  B:0  C:1  D:0  E:0
A:0  B:1  C:1  D:0  E:0
A:0  B:1  C:0  D:1  E:0
A:1  B:1  C:1  D:1  E:1
```

With the car on white paper all five read 0; with a finger or a piece of black tape under one sensor that position reads 1; with the whole row over a black line all five read 1.

![](media/C_06.png)


##### **4.4.2 Test Code:**

```cpp
#include <Wire.h>
#include <PCF8574.h>

PCF8574 pcf8574(0x20);

#define OUTA P4  // Far left
#define OUTB P0  // Left
#define OUTC P1  // Center
#define OUTD P2  // Right
#define OUTE P3  // Far right

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);

  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);

  delay(1000);
}

void loop() {
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  int A = !val.p4; // Far left
  int B = !val.p0; // Left
  int C = !val.p1; // Center
  int D = !val.p2; // Right
  int E = !val.p3; // Far right

  Serial.printf("A:%d  B:%d  C:%d  D:%d  E:%d\n", A, B, C, D, E);

  delay(200);
}
```


##### **4.4.3 Flowchart:**


The read takes only three steps, but bit order and inversion are the two easiest things to get wrong:

![](media/track_read_flow.png)


##### **4.4.4 Code Explanation:**


**(1) The five channels are not in pin order**

```cpp
#define OUTA P4  // Far left
#define OUTB P0  // Left
#define OUTC P1  // Center
#define OUTD P2  // Right
#define OUTE P3  // Far right
```

The leftmost sensor is wired to P4; only then do P0-P3 follow, because of the expansion board's routing. Treating P0-P4 as left-to-right shifts every channel by one position and the car runs off the line in Experiment 2.

**(2) Set inputs first, then speed up I2C**

```cpp
  Wire.begin();
  Wire.setClock(400000);

  pcf8574.begin();
  pcf8574.pinMode(OUTA, INPUT);
  pcf8574.pinMode(OUTB, INPUT);
  pcf8574.pinMode(OUTC, INPUT);
  pcf8574.pinMode(OUTD, INPUT);
  pcf8574.pinMode(OUTE, INPUT);
```

PCF8574 pins are quasi-bidirectional: output drives strongly, but an input must first be written high to release the line so the external circuit can pull it low. `pinMode(pin, INPUT)` does that — miss any of the five and that pin stays low. The code then inverts every channel with `!`, so a raw low level prints as 1 and looks like 'all sensors on the line' even though nothing is under them. In other words, the raw pin level and the printed value are opposites: raw 0 (line detected) becomes printed 1, raw 1 (white paper) becomes printed 0. `Wire.begin()` uses the default IO8/IO9, shared with the matrix; Lesson 8 puts both in one sketch and must hand the bus back and forth. `setClock(400000)` runs at the PCF8574's maximum, cutting one byte read from about 0.9 ms to about 45 microseconds, fast enough for a moving car.

**(3) Read all eight bits once, then invert each channel**

```cpp
  PCF8574::DigitalInput val = pcf8574.digitalReadAll();

  int A = !val.p4; // Far left
  int B = !val.p0; // Left
  int C = !val.p1; // Center
  int D = !val.p2; // Right
  int E = !val.p3; // Far right
```

`digitalReadAll()` fetches all eight pins in a single I2C transaction instead of five separate reads; P5-P7 are unused. An infrared pair over a black line reflects little light and the module outputs low, so 'line detected' reads as 0. Applying `!` makes 1 mean 'on the line' and keeps the rest of the logic readable.


#### **4.5 Experiment 2: Line Tracking**


Put the Mini Tracked Tank V4.0 on a black track, press reset, and let go: it completes a lap on its own, quick on the straights, easing the inner wheel back into line through gentle curves, and pivoting in place at a right-angle corner. In Experiment 1 you only watched the five readings; now they actually drive the car, and even a lost line can be searched out.



##### **4.5.1 Expected Behavior:**


This lesson's code does not print anything to the Serial Monitor while running (there is no `Serial.print` in `setup()` or `loop()`, so the 5 ms rhythm is left entirely to the motors); simply observe the car following the line.

| Situation | Behavior |
| --- | --- |
| Centered on the line | Straight ahead at speed 115 |
| Gentle curve | Inner wheel slows, the body eases smoothly back onto the line |
| Right-angle turn | Inner wheel briefly reverses, the car pivots on the spot |
| Ran off the end of the line | Turns on the spot to search; if it finds the line within 1.5 s it carries on |
| Completely off the line | Stops after 1.5 s |

![](media/A7.gif)


##### **4.5.2 Test Code:**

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


##### **4.5.3 Flowchart:**


The five-bit `state` value is the fork in the road for the whole program — look at this diagram before reading the `switch`:

![](media/track_car_flow.png)


##### **4.5.4 Code Explanation:**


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


#### **4.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Expander | PCF8574, I2C to 8-bit parallel |
| I2C address | 0x20 (A2 A1 A0 tied low) |
| SDA / SCL | IO8 / IO9 |
| Channels used | 5: P4 P0 P1 P2 P3 (left to right) |
| Logic | reads 0 on black line, inverted to 1 in code |

#### **4.7 Wiring:**

| Signal | Controller GPIO | Notes |
| --- | :---: | --- |
| SDA | IO8 | Shared with the dot matrix DIN; the dot matrix is not used in this lesson |
| SCL | IO9 | Shared with the dot matrix CLK; the dot matrix is not used in this lesson |
| VCC | 5V | Supplied by the expansion board |
| GND | GND | Common ground |

Experiment 2 also requires the left and right wheel motors to be connected:

| Signal | Controller GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

![](media/PRO6.png)

#### **4.8 Troubleshooting:**

##### **4.8.1 Experiment: Line-Tracking Sensor**

(1) All five numbers in the Serial Monitor stay at 0, unchanged by a finger: first check that the line-tracking board's 4P plug is fully seated, then check whether SDA / SCL are reversed. `Wire.begin()` uses IO8/IO9; reversing them won't damage the board, but you won't read a single byte.

(2) Readings occasionally jump: the sensors sit too high or the ambient light is too strong. Line tracking relies on reflected light; keep the sensors 5–8 mm above the floor. Direct noon sunlight makes them read white constantly, so move into the shade and try again.

(3) Read the printed value with the inversion in mind: printed 1 means a channel is over a black line, printed 0 means white paper. All five printing 0 is the normal state on a light surface — it does not indicate a fault. All five printing 1 means either all five channels are over black at once, or the five `pinMode(INPUT)` calls were skipped: an unconfigured PCF8574 pin reads low, and the code's `!` turns that into a printed 1. Only when the numbers never change at all, under a finger as on white paper, should you suspect wiring (see item 1) or a missing power supply.

##### **4.8.2 Experiment: Line Tracking**

(1) The car weaves on straights: lower `BASE_SPEED` from 115, try 100 for example, and check that the sensors aren't too far off the ground — mounted high, the reflection is weak and the direction drifts.

(2) It cuts the inside and runs off on a gentle curve: gentle curves use the fixed line-follow speed, not `RECOVER_OUT` (which only applies to sharp turns and line-search recovery); lower that fixed speed or tune the sensor thresholds instead.

(3) It pivots on a right-angle turn but can't complete it: raise `RECOVER_IN` from 95 to 110 for more power on the reversing side.

(4) The whole car turns the wrong way: first check whether the A and B motor wires are reversed — swapping the two motors' 2P plugs is enough, with no code change. If the wiring is fine, look at the two arguments of `driveMotors()`, which puts the left wheel first.

(5) After a corner the car spins aimlessly and can't find the line: when all five channels read 0 it searches for 1.5 seconds in the direction remembered in `lastDir`, then stops. If this section often loses the line, raise the search time from 1500 to 2000.
