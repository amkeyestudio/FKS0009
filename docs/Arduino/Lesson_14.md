### Lesson 14: TinyVision AI vision camera - Singing and Dancing Car

![](media/lesson_intro_09_5.jpg)

The car does more than see colors and push blocks — it can sing. Hold your face up to the lens on power-up and it grins, sings Happy Birthday once, then switches to color recognition automatically. After that, a red card plays Jingle Bells, yellow plays Twinkle Twinkle Little Star, green plays a We Wish You a Merry Christmas, and blue plays Ode to Joy, all while the car spins and sways on the spot. Four colors, four songs, with a dot matrix smile — like a little dog that sings and dances.

#### **14.1 Expected Behavior:**

- **Mounting B:** the lens faces forward, same as Lesson 12.

On power-up, hold your face about 10–15 cm in front of the lens; the car sings Happy Birthday once, then automatically switches to color recognition. Then hold red, yellow, green and blue cards (or building blocks) up in turn — each color triggers one song:

| Target | Mode | Song | Notes | dot matrix |
| --- | --- | --- | :---: | --- |
| Face | `face` | Happy Birthday | 25 | Smiley |
| Red `RED` | `color` | Jingle Bells | 25 | Smiley |
| Yellow `YELLOW` | `color` | Twinkle Twinkle Little Star | 42 | Smiley |
| Green `GREEN` | `color` | We Wish You a Merry Christmas | 27 | Smiley |
| Blue `BLUE` | `color` | Ode to Joy | 30 | Smiley |

The face triggers only once; after singing, the car switches permanently to color mode and no longer looks for a face. A color card held still plays once; after the song it pauses 1 second and the smile stays on. Take the card away and hold it back up to trigger it again. While singing, the car spins and sways on the spot, then makes a reverse turn to restore its starting orientation before stopping. When idle, the dot matrix shows two eyes glancing left and right, switching direction every 0.5 seconds.

![](media/P14.gif)

#### **14.2 Test Code:**

```cpp
#include "AiCam.h"  // Vision module driver

// =====Vision module serial port=====
// Development board RX <- module TX, development board TX -> module RX, common ground required
#define CAM_RX 18  // Development board receive pin
#define CAM_TX 17  // Development board transmit pin

// =====Dot matrix pins=====
#define CLK_Pin 9  // Clock, to dot matrix CLK
#define DIN_Pin 8  // Data, to dot matrix DIN

// =====Buzzer pin=====
// Passive buzzer is on the expansion board, no external wiring
#define BUZZER_PIN 10  // Onboard buzzer, IO10

// =====Motor pins=====
// Channel A drives the left wheel, channel B drives the right wheel
#define MOTOR_AIN 38  // Channel A direction: left wheel
#define MOTOR_AEN 21  // Channel A speed: left wheel
#define MOTOR_BIN 40  // Channel B direction: right wheel
#define MOTOR_BEN 41  // Channel B speed: right wheel

// =====Face index=====
#define FACE_LOOK_LEFT  0  // Look left
#define FACE_LOOK_RIGHT 1  // Look right
#define FACE_SMILE      2  // Smile: target color recognized

// =====Eye animation=====
#define LOOK_INTERVAL 500  // Left/right look switch interval in ms

// =====Dance speed=====
#define SPEED_DANCE 100  // Speed of the in-place spin while singing

// 16 bytes for 16 columns, each byte is one column of 8 rows, bit0 is the top row

// Look left: both pupils shifted left
unsigned char look_left[] = {
  0x00, 0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00,
  0x00, 0x3c, 0x4e, 0x4e, 0x42, 0x3c, 0x00, 0x00
};

// Look right: both pupils shifted right
unsigned char look_right[] = {
  0x00, 0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00,
  0x00, 0x3c, 0x42, 0x4e, 0x4e, 0x3c, 0x00, 0x00
};

// Smile: shown when red is recognized
unsigned char smile[] = {
  0x00, 0x00, 0x1c, 0x02, 0x02, 0x02, 0x5c, 0x40,
  0x40, 0x5c, 0x02, 0x02, 0x02, 0x1c, 0x00, 0x00
};

// =====Happy Birthday notes=====
// Scale frequencies: indices 0-6 low, 7-13 middle, 14-20 high
int doremi[] = {
  262, 294, 330, 349, 392, 440, 494,
  523, 587, 659, 698, 784, 880, 988,
  1047, 1175, 1319, 1397, 1568, 1760, 1967
};

// Numbered notation: subtract 1 for the doremi index
int happybirthday[] = {
  5, 5, 6, 5, 8, 7,
  5, 5, 6, 5, 9, 8,
  5, 5, 12, 10, 8, 7, 6,
  11, 11, 10, 8, 9, 8
};

// Rhythm: beats per note, times 200 ms gives the duration
int meter[] = {
  1, 1, 2, 2, 2, 4,
  1, 1, 2, 2, 2, 4,
  1, 1, 2, 2, 2, 2, 2,
  1, 1, 2, 2, 2, 4
};

// =====Jingle Bells notes=====
// Note names E E E E E E E G C D E F F F F F E E E E D D E D G
// Numbers 1-7 are middle C octave, 8-14 the higher octave; subtract 1 for the doremi index
int jinglebells[] = {
  3, 3, 3, 3, 3, 3, 3,
  5, 8, 9, 10,
  11, 11, 11, 11, 11,
  10, 10, 10, 10,
  9, 9, 10, 9, 5
};

// Rhythm: most notes 1 beat, the last note of each phrase 2 beats
int jingleMeter[] = {
  1, 1, 2, 1, 1, 2, 1,
  1, 1, 1, 2,
  1, 1, 1, 1, 2,
  1, 1, 1, 1,
  1, 1, 1, 1, 2
};

// =====We Wish You a Merry Christmas notes=====
// Numbers 1-7 are middle C octave, 8-14 the higher octave; subtract 1 for the doremi index
int merrychristmas[] = {
  5, 8, 8, 9, 8, 7, 6, 6,
  9, 9, 10, 9, 8, 7,
  5, 10, 10, 11, 10, 9, 8,
  6, 5, 6, 9, 7, 8
};

// Rhythm: beats per note, times 200 ms gives the duration
int merryMeter[] = {
  1, 1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 4
};

// =====Twinkle Twinkle Little Star notes=====
// Range C4-A4, numbers 1-6 are all in the low octave of the scale table
int twinkle[] = {
  1, 1, 5, 5, 6, 6, 5,
  4, 4, 3, 3, 2, 2, 1,
  5, 5, 4, 4, 3, 3, 2,
  5, 5, 4, 4, 3, 3, 2,
  1, 1, 5, 5, 6, 6, 5,
  4, 4, 3, 3, 2, 2, 1
};

// Rhythm: first 6 notes of each phrase 1 beat each, last note 2 beats
int twinkleMeter[] = {
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 2
};

// =====Ode to Joy notes (theme of Beethoven Symphony No. 9)=====
// Range C4-G4, numbers 1-5 are all in the low octave of the scale table
int odejoy[] = {
  3, 3, 4, 5, 5, 4, 3, 2, 1, 1, 2, 3, 3, 2, 2,
  3, 3, 4, 5, 5, 4, 3, 2, 1, 1, 2, 3, 2, 1, 1
};

// Rhythm: each note 1 beat, phrase endings extended to 2 and 4 beats
int odejoyMeter[] = {
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4
};

void playSong(int notes[], int beats[], int count);  // Play a song
void driveMotors(int leftSpeed, int rightSpeed);     // Differential motor drive
void spinLeft(int speed);                             // Spin left
void spinRight(int speed);                            // Spin right
void stopCar();                                       // Stop

AiCam aiCam(CAM_RX, CAM_TX);  // Vision module instance

String lastColor = "";        // Last triggered color, for de-duplication
int curFace = -1;             // Current face, -1 means none shown
bool lookingLeft = true;      // Current direction of the eyes
unsigned long lastLook = 0;   // Time of the last direction switch
bool colorStage = false;      // Current stage: false for face, true for color

void setup() {
  Serial.begin(115200);

  // Pull both dot matrix lines high to idle the bus
  pinMode(CLK_Pin, OUTPUT);
  pinMode(DIN_Pin, OUTPUT);
  digitalWrite(CLK_Pin, HIGH);
  digitalWrite(DIN_Pin, HIGH);

  // Buzzer pin as output
  pinMode(BUZZER_PIN, OUTPUT);

  // Motor pins: direction pins as outputs, speed pins on PWM
  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);  // 1 kHz, 8-bit
  ledcAttach(MOTOR_AEN, 1000, 8);
  stopCar();                       // Stop the car on power-up

  // Start the vision module in face mode first: sing Happy Birthday on seeing a face, then switch to color mode
  aiCam.begin();
  aiCam.setMode("face");

  showFace(FACE_LOOK_LEFT);  // Look left on power-up
  Serial.println("Face first: Happy Birthday; then four colors (red Jingle Bells / yellow Twinkle / green Christmas / blue Ode to Joy)");
  delay(1000);  // Wait for the module to finish switching
}

void loop() {
  aiCam.readSerial();  // Read the serial port and update the buffer

  // =====Stage 1: face mode, sing Happy Birthday once on seeing a face, then switch to color mode=====
  if (!colorStage) {
    if (aiCam.isFaceValid()) {
      showFace(FACE_SMILE);                 // Show a smile while singing
      playSong(happybirthday, meter, 25);   // Happy Birthday, blocks internally
      stopCar();                            // Stop after singing
      aiCam.flushInput();                   // Discard data queued while singing
      aiCam.setMode("color");               // Switch to color mode once
      delay(1000);                          // Wait for the module to finish switching
      aiCam.flushInput();                   // Flush stale frames from the switch again
      aiCam.clearColor();                   // Clear the color buffer
      colorStage = true;                    // Enter the color stage, never return to face
      showFace(FACE_SMILE);                 // Keep the smile after singing
      return;
    }
  } else {
    // =====Stage 2: color mode, four colors each play a song=====
    String color = aiCam.getColor();  // Current recognized color

    // Target color removed, unlock to allow the next trigger
    if (!aiCam.isColorValid() ||
        (color != "RED" && color != "YELLOW" && color != "GREEN" && color != "BLUE")) {
      lastColor = "";
    }

    // New target color: four colors each play a song
    if (aiCam.isColorValid() &&
        (color == "RED" || color == "YELLOW" || color == "GREEN" || color == "BLUE")
        && color != lastColor) {
      lastColor = color;      // Record first to avoid repeated triggers
      showFace(FACE_SMILE);   // Show a smile while singing
      if (color == "RED") {
        playSong(jinglebells, jingleMeter, 25);  // Jingle Bells
      } else if (color == "YELLOW") {
        playSong(twinkle, twinkleMeter, 42);     // Twinkle Twinkle Little Star
      } else if (color == "GREEN") {
        playSong(merrychristmas, merryMeter, 27);// We Wish You a Merry Christmas
      } else {
        playSong(odejoy, odejoyMeter, 30);       // Ode to Joy
      }
      stopCar();              // Stop after singing
      aiCam.flushInput();     // Discard data queued while singing
      aiCam.clearColor();     // Clear the color buffer
      showFace(FACE_SMILE);   // Keep the smile after singing
      delay(1000);            // Pause 1 second before watching again
      return;
    }
  }

  // Standby: eyes look left and right (shared by both stages)
  if (millis() - lastLook >= LOOK_INTERVAL) {
    lastLook = millis();  // Record this switch time
    lookingLeft = !lookingLeft;  // Flip left/right
    showFace(lookingLeft ? FACE_LOOK_LEFT : FACE_LOOK_RIGHT);
  }

  delay(20);  // Yield the CPU to avoid spinning
}

// =====Play a song (car dances along, returns to start when done)=====
// notes is the numbered-notation array, beats the matching beat counts, count the number of notes
// One cycle every 8 notes: first 4 beats turn left, last 4 turn right, giving a spin plus sway
// Left and right turn times are accumulated by beats; after the song a reverse turn cancels the net rotation and restores the starting orientation
void playSong(int notes[], int beats[], int count) {
  long netSpin = 0;  // Net rotation time in ms: left positive, right negative
  for (int i = 0; i < count; i++) {
    int frequency = doremi[notes[i] - 1];  // Numbered notation minus 1 gives the frequency
    tone(BUZZER_PIN, frequency);            // Sound on
    long ms = (long)beats[i] * 200 + 20;    // Turn time for this note: sounding + pause
    if (i % 8 < 4) {
      spinLeft(SPEED_DANCE);                // First 4 beats turn left
      netSpin += ms;                        // Left turn adds positive
    } else {
      spinRight(SPEED_DANCE);               // Last 4 beats turn right
      netSpin -= ms;                        // Right turn adds negative
    }
    delay(beats[i] * 200);                  // Hold for the beat
    noTone(BUZZER_PIN);                     // Sound off
    delay(20);                              // Pause between notes
  }
  // Return: rotate back by the net amount so the car faces its starting direction
  if (netSpin > 0) {
    spinRight(SPEED_DANCE);  // Turned left too much, compensate right
    delay(netSpin);
  } else if (netSpin < 0) {
    spinLeft(SPEED_DANCE);   // Turned right too much, compensate left
    delay(-netSpin);
  }
  stopCar();                 // Stop after returning
}

// =====Dot matrix display=====
// Only redraw when the face changes, so frequent software I2C does not slow the main loop
void showFace(int face) {
  if (face == curFace) return;  // Face unchanged
  curFace = face;               // Record the current face

  if (face == FACE_LOOK_LEFT) {
    matrix_display(look_left);   // Look left
  } else if (face == FACE_LOOK_RIGHT) {
    matrix_display(look_right);  // Look right
  } else {
    matrix_display(smile);       // Smile
  }
}

// Write a 16-byte font pattern to the dot matrix display memory
// Flow: write-data command -> start address -> send 16 bytes -> turn on display
void matrix_display(unsigned char matrix_value[]) {
  // 0x40: write-data mode, address auto-increments
  IIC_start();
  IIC_send(0x40);
  IIC_end();

  // 0xC0: display memory start address 0
  IIC_start();
  IIC_send(0xC0);

  // Send 16 columns in a row
  for (int i = 0; i < 16; i++) {
    IIC_send(matrix_value[i]);
  }
  IIC_end();

  // 0x8A: turn on display
  IIC_start();
  IIC_send(0x8A);
  IIC_end();
}

// Start condition: DIN falls while CLK is high
void IIC_start() {
  digitalWrite(CLK_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, HIGH);
  delayMicroseconds(3);
  digitalWrite(DIN_Pin, LOW);
  delayMicroseconds(3);
}

// Send one byte, LSB first: set data while CLK is low, sample on rising edge
void IIC_send(unsigned char send_data) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK_Pin, LOW);  // Pull clock low, prepare data
    delayMicroseconds(3);

    // Send bit by bit starting from bit0
    if (send_data & 0x01) {
      digitalWrite(DIN_Pin, HIGH);
    } else {
      digitalWrite(DIN_Pin, LOW);
    }
    delayMicroseconds(3);

    digitalWrite(CLK_Pin, HIGH); // Pull clock high, module samples
    delayMicroseconds(3);

    send_data = send_data >> 1;  // Shift right for the next bit
  }
}

// Stop condition: DIN rises while CLK is high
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

// =====Motor driver=====
// Channel A is the left wheel, channel B the right; clamp to +/-255 then take the absolute value for duty cycle
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Clamp left wheel
  rightSpeed = constrain(rightSpeed, -255, 255);  // Clamp right wheel

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // High: forward
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Low: reverse
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // High: forward
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Low: reverse
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }
}

// Spin left: left wheel back, right wheel forward
void spinLeft(int speed)  { driveMotors(-speed, speed); }

// Spin right: left wheel forward, right wheel back
void spinRight(int speed) { driveMotors(speed, -speed); }

// Stop: both duty cycles zero
void stopCar()            { driveMotors(0, 0); }
```

:::{admonition} Note
:class: note
**This lesson's project has three files**: `01_Color_Buzzer.ino`, `AiCam.h`, and `AiCam.cpp`. All serial traffic and string parsing for the vision module live in `AiCam.cpp`; put all three files in the same folder — compilation fails if any is missing.
:::

#### **14.3 Flowchart:**

On power-up it enters face mode; after detecting a face and singing Happy Birthday it switches to color mode. From then on each loop reads the color, and a new target color selects a song and starts the song-and-dance; when the song ends it clears the buffer and returns to idle:

![](media/color_buzzer_flow.svg)

#### **14.4 Code Explanation:**

**(1) Face first, then switch to color**

```cpp
  // Start the vision module in face mode first: sing Happy Birthday on seeing a face, then switch to color mode
  aiCam.begin();
  aiCam.setMode("face");
```

`color` and `face` are mutually exclusive modes — the module runs only one algorithm at a time and cannot recognize a face and a color simultaneously. So the flow is split into stages: power up with `setMode("face")`, and use `colorStage` in `loop()` to track the current stage. When `isFaceValid()` is true (face center X greater than 1), sing Happy Birthday once, then call `setMode("color")` to switch to color mode, set `colorStage` to `true`, and never return to face mode. Switching takes a few hundred milliseconds for the module to restart recognition, so `setMode()` is followed by `delay(1000)`, and `flushInput()` is called twice to discard frames queued during the switch — without that cleanup, stale face-mode data would be misread as a color event.

**(2) A song is just a list of numbered notation**

```cpp
int jinglebells[] = {
  3, 3, 3, 3, 3, 3, 3,
  5, 8, 9, 10,
  11, 11, 11, 11, 11,
  10, 10, 10, 10,
  9, 9, 10, 9, 5
};
```

Take Jingle Bells, triggered by red, as an example: the array stores numbered notation, not frequencies. Subtract 1 from a number to index the `doremi[]` frequency table: 3 maps to `doremi[2]` = 330 Hz (mi), and 5 maps to `doremi[4]` = 392 Hz (sol). Each song has a matching beat array (such as `jingleMeter[]`); beats times 200 ms is the note duration. The four songs differ in length — Jingle Bells 25 notes, Twinkle Twinkle Little Star 42, We Wish You a Merry Christmas 27, Ode to Joy 30 — and `playSong()` takes the note array, beat array and count together. The Happy Birthday sung in the face stage is stored the same way as `happybirthday[]`.

**(3) The target color must be removed to unlock, or it keeps singing**

```cpp
  // Target color removed, unlock to allow the next trigger
  if (!aiCam.isColorValid() ||
      (color != "RED" && color != "YELLOW" && color != "GREEN" && color != "BLUE")) {
    lastColor = "";
  }
```

The camera scans more than ten times a second, so the same card is read over and over. A recognized target color is written to `lastColor`, and the same color on the next read is skipped, so each song plays once. **Only when the card is removed and no target color is in view is `lastColor` cleared**, allowing a second trigger when it is held back up. Without a delay before `return`, `loop()` would spin and eat the CPU, so a `delay(20)` is left at the end.

**(4) Singing and dancing share one loop, and the car returns to start**

```cpp
void playSong(int notes[], int beats[], int count) {
  long netSpin = 0;  // Net rotation time in ms: left positive, right negative
  for (int i = 0; i < count; i++) {
    int frequency = doremi[notes[i] - 1];  // Numbered notation minus 1 gives the frequency
    tone(BUZZER_PIN, frequency);            // Sound on
    long ms = (long)beats[i] * 200 + 20;    // Turn time for this note: sounding + pause
    if (i % 8 < 4) {
      spinLeft(SPEED_DANCE);                // First 4 beats turn left
      netSpin += ms;                        // Left turn adds positive
    } else {
      spinRight(SPEED_DANCE);               // Last 4 beats turn right
      netSpin -= ms;                        // Right turn adds negative
    }
    delay(beats[i] * 200);                  // Hold for the beat
    noTone(BUZZER_PIN);                     // Sound off
    delay(20);                              // Pause between notes
  }
  // Return: rotate back by the net amount so the car faces its starting direction
  if (netSpin > 0) {
    spinRight(SPEED_DANCE);  // Turned left too much, compensate right
    delay(netSpin);
  } else if (netSpin < 0) {
    spinLeft(SPEED_DANCE);   // Turned right too much, compensate left
    delay(-netSpin);
  }
  stopCar();                 // Stop after returning
}
```

For every note, the motor turns too: the first 4 notes turn left, the last 4 turn right (`i % 8 < 4`), cycling every 8 notes so the car draws a "four beats left, four beats right" circle on the spot. Note length comes from the beat count; during `delay(beats[i] * 200)` the `tone()` keeps sounding and the motor keeps turning, and `noTone()` silences for 20 ms between notes to form a gap.

The problem is that the note count is not always a multiple of 8 and the beats differ, so the accumulated left and right turn times do not match — the car ends up facing a crooked direction. `netSpin` records left turn time as positive and right as negative, summing to the net rotation; after the song it turns back by the same amount using the sign, bringing the net rotation to zero so the car faces its starting direction before stopping. `tone()` and `ledcWrite()` drive the buzzer and the motor separately without competing.

**(5) Clamp the motor first, then set direction by sign**

```cpp
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);  // Clamp left wheel
  rightSpeed = constrain(rightSpeed, -255, 255);  // Clamp right wheel

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);     // High: forward
    ledcWrite(MOTOR_BEN, rightSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_BIN, LOW);      // Low: reverse
    ledcWrite(MOTOR_BEN, -rightSpeed); // Take absolute value
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);    // High: forward
    ledcWrite(MOTOR_AEN, leftSpeed);  // Duty cycle = speed
  } else {
    digitalWrite(MOTOR_AIN, LOW);     // Low: reverse
    ledcWrite(MOTOR_AEN, -leftSpeed); // Take absolute value
  }
}
```

`ledcWrite()` only accepts a duty cycle from 0 to 255, while direction comes from the high or low level of the direction pins (AIN/BIN). So the speed is first clamped with `constrain()` to ±255; forward uses the duty cycle directly, reverse uses its absolute value with the direction pin pulled low. `spinLeft(-speed, speed)` drives the left wheel back and the right wheel forward, spinning the car left on the spot; `spinRight()` is the opposite. Reversing the signs turns the car the other way.

#### **14.5 Troubleshooting:**
##### **14.5.1 Experiment: Singing and Dancing Car**

(1) **It keeps singing while the card is held still**: normally each song plays once. If it repeats, check whether the card is wobbling at the edge of the frame — a color that comes and goes keeps clearing `lastColor`. Hold the card steady and face the lens squarely.

(2) **The buzzer is silent**: confirm it is a passive buzzer (onboard IO10); a passive buzzer needs `tone()` to supply a frequency, while an active buzzer only needs a high level and will not sing notes here. Also, `tone()` shares a timer with LEDC; if the motor judders or there is no sound after flashing, first check that their channels do not conflict.

(3) **A color is recognized but the song is wrong**: the four color mappings are in the `if/else` of `loop()` — red = Jingle Bells, yellow = Twinkle Twinkle Little Star, green = We Wish You a Merry Christmas, blue = Ode to Joy. Check that the card color is pure; under warm light yellow is often read as red, so switch to white light and try again.

(4) **The spin is too large or too small**: `SPEED_DANCE` (default 100) controls the dance speed; tune it between 60 and 150 to find a suitable amplitude. Too fast and the car flings itself off the field, too slow and the dancing is not visible.

(5) **Color recognition does not respond after the face song**: after the face stage calls `setMode("color")` there is a 1-second delay for the module to switch, and cards held up during that window have no effect — wait 1 second and hold it up again. If it still does not respond, check the serial monitor for the post-switch message — the module recognizes only one mode, and if it never switched it stays in the face stage.
