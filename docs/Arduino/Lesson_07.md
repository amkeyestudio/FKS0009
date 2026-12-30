### Lesson 7: Infrared Remote Control

#### **7.1 Introduction:**

![](media/intro_10.jpg)

Your TV remote can drive this car too. Infrared remote control works by blinking an invisible light in a coded pattern each time you press a key; a receiver on the car translates it back. Experiment 1 teaches the car to hear the keys and print their codes; Experiment 2 wires the four arrow keys to the motors — press and it moves, release and it stops.

#### **7.2 Parts List:**

Parts used in this lesson:

| 17-key infrared remote ×1 | IR receiver ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_12.png) | ![](../media/ir_receiver.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | Mini tracked tank robot chassis ×1 |  |
| ![](../media/kit_03.png) | ![](../media/kit_02.png) |  |

**⚠️The receiver sits on the expansion board; everything here was installed in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. For the complete kit, see the parts list in Section 1.4.**

#### **7.3 Principle:**

![](media/principle_07_ir.png)

An infrared remote does not send key numbers; it sends a frame of pulses encoded in time. The remote turns the key into a fixed frame, drives the IR LED, and transmits it on a 38 kHz carrier. The receiver demodulates the light back into a logic level, and the development board decodes the key.

##### **7.3.1 Modulation**

![](media/principle_07_wave.png)

The three traces show the raw signal, the 38 kHz carrier, and the modulated output.

The raw signal is just a sequence of high and low levels representing 0s and 1s. The emitter cannot send that slow pattern straight into the air: sunlight and incandescent lamps also contain infrared, and a low-frequency signal would be lost among them.

Hence the carrier. A 38 kHz square wave is gated by the raw signal — passing while the signal is high, cut off while it is low. The receiver responds only to that 38 kHz rhythm, which is also why remote and receiver have to be a matched pair.

##### **7.3.2 Frame format**

A NEC frame has four parts: a leader (9 ms low, 4.5 ms high) marking the start, a user code identifying the device, a data code carrying the key, and an inverse data code for checking.

Bits are told apart by pulse spacing: 560 µs of high is a 0, 1690 µs of high is a 1. Decoding is simply measuring each high period. The receiver module inverts the carrier, so an emitted burst appears as a low level at the development board pin.

#### **7.4 Experiment 1: IR Receiving**

The remotes for the TV, the air conditioner and toys all use infrared: press a key and what leaves the remote is a stream of invisible light blinking 38,000 times a second — your eye sees nothing, the receiver turns the flicker into 0s and 1s. This lesson drives nothing yet; it only teaches the car to understand the remote and print the key value to the serial port.

##### **7.4.1 Expected Behavior:**

After power-on, the serial port prints:

```text
IR receiver experiment started, point the remote at the car
Waiting for a key...
```

With the remote pointed at the front of the car, pressing a direction key prints:

```text
Protocol: NEC   Key code: 70 (0x46)   Up
Protocol: NEC   Key code: 21 (0x15)   Down
Protocol: NEC   Key code: 68 (0x44)   Left
Protocol: NEC   Key code: 67 (0x43)   Right
Protocol: NEC   Key code: 64 (0x40)   OK / Stop
```

Holding **Up** down prints:

```text
Protocol: NEC   Key code: 70 (0x46)   Up
(Long press active, no more per-frame printing)
```

![](media/C_10.png)

##### **7.4.2 Test Code:**

```cpp
#include <IRremote.hpp>  // IR decoding library

// IR receiver, IO48
#define IR_RECEIVE_PIN 48

// Remote control key code values
// Codes may differ by batch; refer to serial print
#define KEY_UP    70
#define KEY_DOWN  21
#define KEY_LEFT  68
#define KEY_RIGHT 67
#define KEY_STOP  64

void setup() {
  Serial.begin(115200);
  delay(1000);  // Wait for serial to stabilize

  Serial.println("IR receiver experiment started, point the remote at the car");
  IrReceiver.begin(IR_RECEIVE_PIN, DISABLE_LED_FEEDBACK);
  Serial.println("Waiting for a key...");
}

void loop() {
  // Received a decodable frame
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
    static bool lastHolding = false;  // Whether the previous frame was a long press, to avoid duplicate printing

    if (holding) {
      // A long press periodically resends the same code
      if (!lastHolding) {
        Serial.println("(Long press active, no more per-frame printing)");
      }
    } else {
      Serial.print("Protocol: ");
      Serial.print(getProtocolString(IrReceiver.decodedIRData.protocol));
      Serial.print("   Key code: ");
      Serial.print(cmd);
      Serial.print("(0x");
      Serial.print(cmd, HEX);
      Serial.print(")   ");
      Serial.println(keyName(cmd));
    }
    lastHolding = holding;

    IrReceiver.resume();  // Must be called, otherwise only one frame is received
  }
}

// Convert key code to name
const char* keyName(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:    return "Up";
    case KEY_DOWN:  return "Down";
    case KEY_LEFT:  return "Left";
    case KEY_RIGHT: return "Right";
    case KEY_STOP:  return "OK / Stop";
    default:        return "";
  }
}
```

##### **7.4.3 Flowchart:**

Receiving and decoding are two different jobs: `IrReceiver.decode()` turns the light signal back into a frame of data, and only `decodedIRData` holds fields such as the protocol, the key code and whether it was a long press.

![](media/ir_decode_flow.png)

##### **7.4.4 Code Explanation:**

**(1) Key codes belong to this remote**

```cpp
// IR receiver, IO48
#define IR_RECEIVE_PIN 48

// Remote control key code values
// Codes may differ by batch; refer to serial print
#define KEY_UP    70
#define KEY_DOWN  21
#define KEY_LEFT  68
#define KEY_RIGHT 67
#define KEY_STOP  64
```

IO48 is the receiver's signal pin. The five codes are for this particular remote, not universal values; with a different model, read the codes printed on the Serial Monitor and edit these five lines, as the comment at the top warns.

**(2) decode() asks, it does not wait**

```cpp
void loop() {
  // Received a decodable frame
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
```

`decode()` is non-blocking: it returns true when a complete frame has been decoded and false otherwise, so the loop keeps running with no `delay()` and key bounce is captured in full. Experiment 2 relies on that to check its timeout when no key arrives.

**(3) Long presses live in flags; static prevents spam**

```cpp
    if (holding) {
      // A long press periodically resends the same code
      if (!lastHolding) {
        Serial.println("(Long press active, no more per-frame printing)");
      }
```

Holding an NEC key sends a short repeat frame every 108 ms with the same `command`; only the `IRDATA_FLAGS_IS_REPEAT` bit distinguishes it, otherwise one press becomes dozens. `lastHolding` is `static` so its value survives between `loop()` calls — an ordinary local would reset to false every time and could not print the holding message just once.

**(4) Without resume() you only receive one frame**

```cpp
    IrReceiver.resume();  // Must be called, otherwise only one frame is received
```

The library stops after decoding a frame and waits for you to finish; `resume()` tells it to listen again. Forget it and the symptom is unmistakable: the first key works and then nothing, as if the receiver were broken.

**(5) keyName() just maps codes to names**

```cpp
// Convert key code to name
const char* keyName(uint8_t cmd) {
  switch (cmd) {
    case KEY_UP:    return "Up";
    case KEY_DOWN:  return "Down";
    case KEY_LEFT:  return "Left";
    case KEY_RIGHT: return "Right";
    case KEY_STOP:  return "OK / Stop";
    default:        return "";
  }
}
```

Returning `const char*` returns the address of a string literal, not a copy; `switch` maps one code to one name. `default` returns an empty string so unknown codes print nothing instead of garbage or a crash.

#### **7.5 Experiment 2: IR Remote Control Car**

![](media/intro_11.jpg)

Give the car a remote: press a direction key and it moves, release and it stops. Infrared is one-way, so a 1.5 s watchdog keeps watch — every valid key restarts the timer, and if no new command arrives before it runs out the car stops by itself. This lesson hooks the four direction keys up to four actions.

##### **7.5.1 Expected Behavior:**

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

##### **7.5.2 Test Code:**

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
// Channel A drives the left wheel, channel B drives the right wheel (channel A = left, channel B = right)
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

##### **7.5.3 Flowchart:**

The main loop does two independent things: handle a signal if there is one, and check the timeout if there isn't. Neither blocks the other, so waiting for a key never freezes the car's response:

![](media/ir_car_flow.png)

##### **7.5.4 Code Explanation:**

**(1) Two independent ifs in loop()**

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

When no infrared frame arrives the first `if` is simply skipped and the second still runs — that is what non-blocking means here. The timeout check **must stay outside** `if (decode())`: put it inside and, with no key, it never executes, leaving the car driving at the last speed indefinitely — the key structural point of this lesson.

**(2) Every repeated frame refreshes the timer, including unknown keys**

```cpp
    if (holding) {
      // A long press only refreshes the timeout timer
      lastKeyTime = millis();
    } else if (isKnownKey(cmd)) {
      handleKey(cmd);
      lastKeyTime = millis();
    }
```

Holding a direction key sends a repeat frame every 108 ms; calling `handleKey()` on every one would re-issue 'forward' nine times a second and flood the serial monitor. Here a long press only pushes `lastKeyTime` forward — the action already ran on the original press. `isKnownKey()` keeps number and volume keys from triggering actions, but repeat frames refresh `lastKeyTime` before `isKnownKey()` runs, so holding an undefined key still extends the timeout.

**(3) The timeout variable and 1.5 seconds**

```cpp
// Auto-stop after command timeout (ms) to avoid losing control if the remote disconnects
#define STOP_AFTER 1500

unsigned long lastKeyTime = 0;  // Timestamp of the last valid key press
```

`millis()` returns milliseconds since power-on as an `unsigned long`; using `int` would overflow negative after about 24 days. Infrared is one-way — a released remote, dead batteries, walking out of range and bright-light interference all look identical on the car: no more frames. 1.5 s balances a delay you can feel against how far the car can run. Holding a direction key also relies on it: each 108 ms frame resets the timer, so it never reaches 1500 ms.

#### **7.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Receiver pin | IO48 |
| Carrier frequency | 38 kHz |
| Protocol | NEC |
| Key codes | Up 70, Down 21, Left 68, Right 67, OK 64 |

#### **7.7 Wiring:**

Shared IR receiver wiring for both experiments:

| Receiver pin | Connects to |
| --- | :---: |
| OUT / S | IO48 |
| VCC | 5V |
| GND | GND |

Experiment 2 also connects the wheel motors:

| Signal | Development board GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

![](media/PRO14.png)

#### **7.8 Troubleshooting:**

##### **7.8.1 Experiment: IR Receiving**

If nothing responds, check these three things in order:

(1) Are there batteries in the remote, and has the plastic tab in the battery compartment been pulled out?

(2) Is the receiver's light-sensitive face blocked by the housing? It needs to **see** the remote — a layer of tea-colored acrylic is fine, a layer of black plastic is not.

(3) Distance. IR is effective up to about 8 m indoors, but when aimed straight at strong light (sunlight or an incandescent lamp) it gets drowned out and the range falls to under 1 m.

##### **7.8.2 Experiment: IR Remote Control Car**

(1) Nothing happens at all and the serial port prints no action: the key codes don't match. Macros such as `KEY_UP = 70` were set for the supplied remote; a different remote sends different codes. First read the actual values printed in Experiment 1, then edit these macros to match.

(2) The actions don't match the keys — press **Up** and the car goes backward: the left and right motor wires are reversed, or the two arguments of `goForward()` were swapped. Test the motors individually using the method from Lesson 2 and confirm that channel A drives the left wheel.

(3) The range gets shorter and some presses are missed: the receiver is partly hidden by the car shell. It senses from the side, so mounting it at the front edge of the chassis, facing forward and unobstructed, works best.

(4) The car keeps running after you release the key: the timeout check has failed. `STOP_AFTER` is 1500 ms; check that the `if (millis() - lastKeyTime > STOP_AFTER)` line in `loop()` hasn't been commented out.

(5) One press moves the car once and then nothing: `IrReceiver.resume()` isn't being called. After the library receives a frame it stops and waits for you to process it; without `resume()` it only ever receives the first frame.
