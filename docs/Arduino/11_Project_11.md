### Project 11: IR Remote Control Car

#### **1. Introduction:**

![](media/intro_11.jpg)

Give the car a remote: press a direction key and it moves, release and it stops. Infrared is one-way, so a 1.5 s watchdog keeps watch — every valid key restarts the timer, and if no new command arrives before it runs out the car stops by itself. This lesson hooks the four direction keys up to four actions.


#### **2. Parts List:**
Parts used in this lesson:

| 17-key IR remote control ×1 | IR receiver ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_12.png) | ![](../media/ir_receiver.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | Mini tracked tank robot bottom assembly ×1 |  |
| ![](../media/kit_03.png) | ![](../media/kit_02.png) |  |
> ⚠️ **All parts were installed back in Chapter 2; this table is for reference only — there is nothing to take apart. The wiring notes below only show how the connections are made, for reference; no assembly or disassembly is required. For the complete parts list, see 1.4 Kit Parts List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Receiver pin | IO48 |
| Straight travel speed | 180 |
| Spin-in-place speed | 180 |
| Command timeout | 1500 ms |
| Key codes | Up 70, Down 21, Left 68, Right 67, OK 64 |
| Loop period | No delay; throttled by `decode()` itself |

#### **4. Wiring:**

| Signal | Controller GPIO |
| --- | :---: |
| IR receiver OUT | IO48 |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

#### **5. Flowchart:**

The main loop does two independent things: handle a signal if there is one, and check the timeout if there isn't. Neither blocks the other, so waiting for a key never freezes the car's response:

![](media/ir_car_flow.png)

#### **6. Test Code:**
```cpp
#include <IRremote.hpp>  // Infrared (IR) decoding library

// ===== Pins =====
#define IR_RECEIVE_PIN 48  // IR receiver, IO48

#define MOTOR_AIN 38  // Channel A direction
#define MOTOR_AEN 21  // Channel A speed control
#define MOTOR_BIN 40  // Channel B direction
#define MOTOR_BEN 41  // Channel B speed control

// ===== Speed =====
#define SPEED_RUN  180  // Straight travel
#define SPEED_TURN 180  // Spin in place

// ===== Remote control key values =====
// After changing the remote control, update these values to match the Serial Monitor output
#define KEY_UP    70
#define KEY_DOWN  21
#define KEY_LEFT  68
#define KEY_RIGHT 67
#define KEY_STOP  64

// Auto-stop after command timeout (ms) to avoid losing control if the remote disconnects
#define STOP_AFTER 1500

unsigned long lastKeyTime = 0;  // Timestamp of the last valid key press

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("IR remote control car started; control it with the direction pad");
  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);

  pinMode(MOTOR_BIN, OUTPUT);
  pinMode(MOTOR_AIN, OUTPUT);
  ledcAttach(MOTOR_BEN, 1000, 8);
  ledcAttach(MOTOR_AEN, 1000, 8);

  stopCar();  // Stop on power on
}

void loop() {
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    if (holding) {
      // A long press only refreshes the timeout timer
      lastKeyTime = millis();
    } else if (isKnownKey(cmd)) {
      handleKey(cmd);
      lastKeyTime = millis();
    }

    IrReceiver.resume();
  }

  // Stop if no valid key press for more than 1.5 s
  if (millis() - lastKeyTime > STOP_AFTER) {
    stopCar();
  }
}

// Key handling
void handleKey(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:
      Serial.println("Forward");
      goForward(SPEED_RUN);
      break;
    case KEY_DOWN:
      Serial.println("Backward");
      goBackward(SPEED_RUN);
      break;
    case KEY_LEFT:
      Serial.println("Turn left");
      spinLeft(SPEED_TURN);
      break;
    case KEY_RIGHT:
      Serial.println("Turn right");
      spinRight(SPEED_TURN);
      break;
    case KEY_STOP:
      Serial.println("Stop");
      stopCar();
      break;
    default:
      break;
  }
}

// Whether the key is a defined key
bool isKnownKey(uint8_t cmd) {
  return cmd == KEY_UP || cmd == KEY_DOWN || cmd == KEY_LEFT ||
         cmd == KEY_RIGHT || cmd == KEY_STOP;
}

// ===== Motor driver =====
// Channel A drives the left wheel, channel B drives the right wheel, same as Lesson 7
// If left and right are reversed, swap the two sections below
void driveMotors(int leftSpeed, int rightSpeed) {
  leftSpeed  = constrain(leftSpeed,  -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  // Channel B: right wheel
  if (rightSpeed >= 0) {
    digitalWrite(MOTOR_BIN, HIGH);
    ledcWrite(MOTOR_BEN, rightSpeed);
  } else {
    digitalWrite(MOTOR_BIN, LOW);
    ledcWrite(MOTOR_BEN, -rightSpeed);
  }

  // Channel A: left wheel
  if (leftSpeed >= 0) {
    digitalWrite(MOTOR_AIN, HIGH);
    ledcWrite(MOTOR_AEN, leftSpeed);
  } else {
    digitalWrite(MOTOR_AIN, LOW);
    ledcWrite(MOTOR_AEN, -leftSpeed);
  }
}

void goForward(int speed)  { driveMotors(speed, speed); }    // Forward: both wheels rotate forward at the same speed
void goBackward(int speed) { driveMotors(-speed, -speed); }  // Backward: both wheels rotate in reverse at the same speed
void spinLeft(int speed)   { driveMotors(-speed, speed); }   // Turn left: left wheel backward, right wheel forward
void spinRight(int speed)  { driveMotors(speed, -speed); }   // Turn right: left wheel forward, right wheel backward
void stopCar()             { driveMotors(0, 0); }            // Stop: duty cycle set to zero
```

#### **7. Code Explanation:**
**(1) Pins, speed and key codes**

```cpp
// ===== Pins =====
#define IR_RECEIVE_PIN 48  // IR receiver, IO48

#define MOTOR_AIN 38  // Channel A direction
#define MOTOR_AEN 21  // Channel A speed control
#define MOTOR_BIN 40  // Channel B direction
#define MOTOR_BEN 41  // Channel B speed control

// ===== Speed =====
#define SPEED_RUN  180  // Straight travel
#define SPEED_TURN 180  // Spin in place

// ===== Remote control key values =====
// After changing the remote control, update these values to match the Serial Monitor output
#define KEY_UP    70
#define KEY_DOWN  21
#define KEY_LEFT  68
#define KEY_RIGHT 67
#define KEY_STOP  64
```

- `180` is roughly a 71% duty cycle — higher than the `115` used for line tracking: remote control wants "move the instant you press", not line tracking's fine corrective margin.
- The five key codes match Project 10 exactly, copied from that lesson's serial output; change the remote and you must copy them again.

**(2) Two independent `if`s in `loop()`**

```cpp
void loop() {
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    if (holding) {
      // A long press only refreshes the timeout timer
      lastKeyTime = millis();
    } else if (isKnownKey(cmd)) {
      handleKey(cmd);
      lastKeyTime = millis();
    }

    IrReceiver.resume();
  }

  // Stop if no valid key press for more than 1.5 s
  if (millis() - lastKeyTime > STOP_AFTER) {
    stopCar();
  }
}
```

- The two `if`s are siblings, not nested: with no IR the first is skipped and the timeout still runs — that is "non-blocking".
- Moving the timeout check inside `if (decode())` means it never runs when no key is pressed, so the car keeps charging ahead with its last command — structurally the most important point in the lesson.

**(3) A long press only refreshes the timer**

```cpp
    if (holding) {
      // A long press only refreshes the timeout timer
      lastKeyTime = millis();
    } else if (isKnownKey(cmd)) {
      handleKey(cmd);
      lastKeyTime = millis();
    }
```

- Holding a key sends a repeat frame every 108 ms; calling `handleKey()` on every frame would re-issue "forward" nine times a second, flood the serial output and reset the motor command repeatedly.
- A long press only pushes `lastKeyTime` forward so the timeout doesn't fire — the action already ran on the frame when the key went down.

**(4) Why `isKnownKey()` exists**

```cpp
bool isKnownKey(uint8_t cmd) {
  return cmd == KEY_UP || cmd == KEY_DOWN || cmd == KEY_LEFT ||
         cmd == KEY_RIGHT || cmd == KEY_STOP;
}
```

- Number keys, volume keys and undefined buttons make `handleKey()` fall to `default: break;` — they **should not keep the car alive**.
- The timestamp is refreshed only when `isKnownKey()` is true: a useless key still lets the car stop after 1.5 s — a safety design, not a redundant check.

**(5) Five `case`s in `handleKey()`**

```cpp
void handleKey(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:
      Serial.println("Forward");
      goForward(SPEED_RUN);
      break;
```

- One key maps to one action and every `case` ends with `break`: without it, execution falls through — press forward and the backward code runs.
- `default: break;` catches undefined codes — a second layer of protection after `isKnownKey()` has filtered them.

**(6) `lastKeyTime` and 1.5 s**

```cpp
unsigned long lastKeyTime = 0;  // Timestamp of the last valid key press
```

```cpp
#define STOP_AFTER 1500
```

- `millis()` returns an `unsigned long` of milliseconds since power-on, so the variable must match; an `int` overflows into negatives in roughly 24 days.
- IR is one-way: the car cannot know if a key arrived. Release, dead remote, out of range and strong sunlight all look the same — no more frames.
- 1.5 s balances "a delay a person can feel" against "the car won't run too far"; a real car could use 300 ms but direction changes would stutter.
- Holding a key restarts the timer on every 108 ms frame, so it never reaches 1500 ms; let go and the timer fills up and the car stops.

#### **8. Expected Behavior:**

After power-on the serial port prints the startup message for the IR remote control car. Pressing a direction key prints:

| Key | Serial | Car |
| --- | --- | --- |
| ↑ | Forward | Both wheels rotate forward at the same speed |
| ↓ | Backward | Both wheels rotate in reverse at the same speed |
| ← | Turn left | Left wheel reverses, right wheel goes forward — spin in place |
| → | Turn right | Left wheel goes forward, right wheel reverses |
| OK | Stop | Stops immediately |

About 1.5 s after you release the key, the car stops by itself (nothing more is printed, because `stopCar()` is called silently in the timeout branch).

![](media/A11.gif)

![](media/C_11.png)

#### **9. Troubleshooting:**

(1) Nothing happens at all and the serial port prints no action: the key codes don't match. Macros such as `KEY_UP = 70` were set for the supplied remote; a different remote sends different codes. First read the actual values printed in Project 10, then edit these macros to match.

(2) The actions don't match the keys — press **Up** and the car goes backward: the left and right motor wires are reversed, or the two arguments of `goForward()` were swapped. Test the motors individually using the method from Project 2 and confirm that channel A drives the left wheel.

(3) The range gets shorter and some presses are missed: the receiver is partly hidden by the car shell. It senses from the side, so mounting it at the front edge of the chassis, facing forward and unobstructed, works best.

(4) The car keeps running after you release the key: the timeout check has failed. `STOP_AFTER` is 1500 ms; check that the `if (millis() - lastKeyTime > STOP_AFTER)` line in `loop()` hasn't been commented out.

(5) One press moves the car once and then nothing: `IrReceiver.resume()` isn't being called. After the library receives a frame it stops and waits for you to process it; without `resume()` it only ever receives the first frame.
