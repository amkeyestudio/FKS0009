### Project 2: Motor Driving and Speed Control

#### **1. Introduction:**

![](media/intro_02.jpg)

Last lesson the car was still just a light-up ornament; this lesson it moves on its own for the first time. Speed is a signed number: positive runs forward, negative runs backward, zero stops; the four direction keys map to four motions, and the last stretch ramps the duty cycle up and down so the car builds speed and eases to a stop.


#### **2. Parts List:**
The parts used in this lesson:

| DRV8835 motor expansion board ×1 | Mini tracked tank robot bottom assembly ×1 |
| :---: | :---: |
| ![](../media/kit_04.png) | ![](../media/kit_02.png) |
| 8×16 LED dot matrix display ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_03.png) |

**⚠️The motors come fitted on the chassis at the factory; in Chapter 2 you only stack the expansion board onto the controller. This table is for reference only — nothing needs to be removed; the wiring notes below merely show how the connections are made, again for reference, so no assembly or disassembly is required. For the complete parts list, see the kit list in Section 1.4.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Channel A (silkscreen AIN/AEN, physical left wheel) | Direction pin IO38, speed pin IO21 |
| Channel B (silkscreen BIN/BEN, physical right wheel) | Direction pin IO40, speed pin IO41 |
| Speed range | −255 to +255 (negative reverses, 0 stops) |
| Forward speed | SPEED_RUN = 150 |
| Turning speed | SPEED_TURN = 150 |
| PWM frequency / resolution | 1 kHz, 8-bit (ledcAttach) |
| Speed-sweep demo | Duty cycle 0 → 255 → 0, step 5, 20 ms per step |
| Debug serial | 115200 |


#### **4. Wiring:**

| Motor | Channel (silkscreen) | Direction pin | Speed pin (PWM) |
| --- | :---: | :---: | :---: |
| Left motor (physical left wheel) | Channel A (AIN/AEN) | IO38 | IO21 |
| Right motor (physical right wheel) | Channel B (BIN/BEN) | IO40 | IO41 |


![](media/Moter_8x16.png)

#### **5. Flowchart:**

Speed is signed, so a single branch settles the direction pin and the duty cycle together:

![](media/motor_flow.png)

#### **6. Test Code:**
```cpp
// ===== Pins =====
// Dot matrix display
#define CLK_Pin 9   // Clock
#define DIN_Pin 8   // Data

// Motor driver
#define MOTOR_AIN 38  // Left motor direction
#define MOTOR_AEN 21  // Left motor speed control
#define MOTOR_BIN 40  // Right motor direction
#define MOTOR_BEN 41  // Right motor speed control

// ===== Speed parameters =====
#define SPEED_RUN  150  // Forward speed, 0~255
#define SPEED_TURN 150  // Spot-turn speed, 0~255

// ===== Dot matrix font bitmaps (16 columns x 8 rows) =====
// Heart: forward
unsigned char heart[] = {
  0x00, 0x00, 0x00, 0x00, 0x08, 0x1c, 0x3e, 0x7c,
  0x7c, 0x3e, 0x1c, 0x08, 0x00, 0x00, 0x00, 0x00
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

// Smile: stopped/idle, scrolling during speed change
unsigned char smile[] = {
  0x00, 0x00, 0x1C, 0x02, 0x02, 0x02, 0x5C, 0x40, 
  0x40, 0x5C, 0x02, 0x02, 0x02, 0x1C, 0x00, 0x00
};

// ===== Dot matrix driver =====
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);
    delayMicroseconds(3);
    digitalWrite(DIN_Pin, (send_data & 0x01) ? HIGH : LOW);
    delayMicroseconds(3);
    digitalWrite(CLK_Pin, HIGH);
    delayMicroseconds(3);
    send_data >>= 1;
  }
}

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

void matrix_display(unsigned char matrix_value[]) {
  IIC_start();
  IIC_send(0x40); // Write data mode, auto-increment address
  IIC_end();
  
  IIC_start();
  IIC_send(0xC0); // Start writing at address 0
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();
  
  IIC_start();
  IIC_send(0x8A); // Display on
  IIC_end();
}

// Display the font bitmap shifted left by shift columns
void matrix_display_scroll(unsigned char base_pattern[], int shift) {
  unsigned char scroll_data[16];
  for (int i = 0; i < 16; i++) {
    scroll_data[i] = base_pattern[(i + shift) % 16];
  }
  matrix_display(scroll_data);
}

// ===== Motor driver =====
// Signed speed: forward / reverse / 0 stop
void driveMotors(int rightSpeed, int leftSpeed) {
  rightSpeed  = constrain(rightSpeed,  -255, 255);
  leftSpeed = constrain(leftSpeed, -255, 255);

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

// Each action also refreshes the dot matrix pattern
void goForward(int speed) {
  matrix_display(heart);        // Forward: heart
  driveMotors(speed, speed);
}

void goBackward(int speed) {
  matrix_display(arrow_down);   // Backward: down arrow
  driveMotors(-speed, -speed);
}

void spinRight(int speed) {
  matrix_display(arrow_left);   // Spot turn right, dot matrix shows left arrow
  driveMotors(-speed, speed);
}

void spinLeft(int speed) {
  matrix_display(arrow_right);  // Spot turn left, dot matrix shows right arrow
  driveMotors(speed, -speed);
}

void stopCar() {
  matrix_display(smile);        // Stop: smile
  driveMotors(0, 0);
}

// ===== Initialization =====
void setup() {
  Serial.begin(115200);

  // Clear dot matrix display on power on
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);
  unsigned char clear_data[16] = {0};
  matrix_display(clear_data);

  // Direction pins as output, speed pins use PWM
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);

  // Stop and show smile on power on
  stopCar();
  Serial.println("Motor driving experiment starts, action in 1 second");
  delay(1000);
}

// ===== Main loop =====
void loop() {
  // Forward for 2 s
  Serial.println("Forward (show heart)");
  goForward(SPEED_RUN);
  delay(2000);

  stopCar();
  delay(500);

  // Backward for 2 s
  Serial.println("Backward (show down arrow)");
  goBackward(SPEED_RUN);
  delay(2000);

  stopCar();
  delay(500);

  // Spot turn right for 1.5 s
  Serial.println("Spot turn right");
  spinRight(SPEED_TURN);
  delay(1500);

  stopCar();
  delay(500);

  // Spot turn left for 1.5 s
  Serial.println("Spot turn left");
  spinLeft(SPEED_TURN);
  delay(1500);

  stopCar();
  delay(1000);

  // Speed control: duty cycle 0→255→0, dot matrix scrolls along
  int scroll_step = 0;

  Serial.println("Accelerate: duty cycle 0 -> 255");
  for (int duty = 0; duty <= 255; duty += 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }

  Serial.println("Decelerate: duty cycle 255 -> 0");
  for (int duty = 255; duty >= 0; duty -= 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }

  stopCar();
  Serial.println("Stop, next round in 2 seconds");
  delay(2000);
}
```

#### **7. Code Explanation:**

**(1) driveMotors(): the sign sets direction, the absolute value sets PWM**

```cpp
// Signed speed: forward / reverse / 0 stop
void driveMotors(int rightSpeed, int leftSpeed) {
  rightSpeed  = constrain(rightSpeed,  -255, 255);
  leftSpeed = constrain(leftSpeed, -255, 255);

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
```

The parameter order is **right wheel first**, and all the action functions follow it. `constrain()` clamps both speeds to +/-255 so PWM cannot overflow. The `BIN` pin takes direction from the sign, while `ledcWrite()` only accepts 0-255, so the negative branch passes `-rightSpeed`. Passing a negative value straight to `ledcWrite()` turns it into a large unsigned number and the motor runs wild. The left-wheel branch is identical with `AIN`/`AEN`.

**(2) Four actions differ only in their signs**

```cpp
void spinRight(int speed) {
  matrix_display(arrow_left);   // Spot turn right, dot matrix shows left arrow
  driveMotors(-speed, speed);
}

void spinLeft(int speed) {
  matrix_display(arrow_right);  // Spot turn left, dot matrix shows right arrow
  driveMotors(speed, -speed);
}
```

`spinRight()` gives the right wheel a negative speed and the left a positive one: one reverses, one drives forward, and the car pivots right. The panel shows a left arrow because a right turn looks leftward from the car's viewpoint. `goForward()` and `goBackward()` simply give both wheels the same sign. These four functions are the interface used again and again by the avoidance and line-following lessons.

**(3) ledcAttach() does not set pin direction**

```cpp
  // Direction pins as output, speed pins use PWM
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  pinMode(MOTOR_BEN, OUTPUT);
  pinMode(MOTOR_AEN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
```

1 kHz is the PWM frequency; you may hear a faint whine near the motors, which is normal. Eight bits means 0-255, which is where the +/-255 clamp comes from. All four motor pins need `pinMode(OUTPUT)` before `ledcAttach()` — the latter does not change pin direction, and omitting `pinMode()` leaves the motor still. Moving to 10 bits would mean changing the clamp and every speed constant.

**(4) Speed ramp: ease on, change the picture slowly**

```cpp
  // Speed control: duty cycle 0→255→0, dot matrix scrolls along
  int scroll_step = 0;

  Serial.println("Accelerate: duty cycle 0 -> 255");
  for (int duty = 0; duty <= 255; duty += 5) {
    driveMotors(duty, duty);
    if (duty % 20 == 0) {
      matrix_display_scroll(heart, scroll_step++);
    }
    delay(20);
  }
```

`duty` rises by 5 every 20 ms and reaches 255 in about a second; the deceleration loop just changes `+= 5` to `-= 5`. `duty % 20 == 0` makes the panel change frame only every 20 steps — without it, 51 iterations would roll the 16 frames more than three times and look like flicker. The modulo scrolling was explained in lesson 1; here it is simply wrapped in a function.

#### **8. Expected Behavior:**

After power-on the car stops with a smiley on the display, then enters the loop after 1 second and runs through:

1. Forward for 2 seconds (heart on the dot matrix);
2. Stop for 0.5 seconds (smiley);
3. Backward for 2 seconds (down arrow on the dot matrix);
4. Stop for 0.5 seconds;
5. Spot turn right for 1.5 seconds (left arrow on the dot matrix);
6. Stop for 0.5 seconds;
7. Spot turn left for 1.5 seconds (right arrow on the dot matrix);
8. Stop for 1 second;
9. Speed sweep: duty cycle 0→255→0, the car changes speed smoothly with it and the heart scrolls along;
10. Stop for 2 seconds, then go back to step 1.

The current action is printed to the serial port at the same time (115200). If the car completes a round of **forward — backward — right turn — left turn — speed sweep** with the dot matrix icon changing to match each action, everything is working.

![](media/A2.gif)

![](media/C_02.png)

#### **9. Troubleshooting:**

(1) The wheels buzz but refuse to turn: the speed is too low to clear the startup dead zone. Put `SPEED_RUN` and `SPEED_TURN` in the region of 150 — don't use values in the teens or twenties.

(2) Turning goes the opposite way: don't rush to change the program. First check channels A and B against the left and right wheels using the wiring table in Section 2.3.1, and confirm that channel A drives the left wheel.

(3) It only turns one way and won't reverse: the direction pins in `driveMotors()` are written according to the sign of the speed — pass 0 or a positive value and the direction pin stays `HIGH`; reversing requires a negative value, which is exactly what `goBackward()` does with `driveMotors(-speed, -speed)`. If your own call forgets the minus sign, the car will only ever go one way.

(4) The car shoots off on power on: you left `stopCar()` out at the end of `setup()`, or didn't set the duty cycle to 0 right after `ledcAttach()`.
