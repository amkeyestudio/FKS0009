### Project 10: IR Receiving

#### **1. Introduction:**

![](media/intro_10.jpg)

The remotes for the TV, the air conditioner and toys all use infrared: press a key and what leaves the remote is a stream of invisible light blinking 38,000 times a second — your eye sees nothing, the receiver turns the flicker into 0s and 1s. This lesson drives nothing yet; it only teaches the car to understand the remote and print the key value to the serial port.


#### **2. Parts List:**
Parts used in this lesson:

| 17-key IR remote control ×1 | IR receiver ×1 |
| :---: | :---: |
| ![](../media/kit_12.png) | ![](../media/ir_receiver.png) |
| DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The IR receiver is already mounted on the expansion board; this table is for reference only — there is nothing to take apart. The wiring notes below only show how the connections are made, for reference; no assembly or disassembly is required. For the complete parts list, see 1.4 Kit Parts List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Receiver pin | IO48 |
| Carrier frequency | 38 kHz |
| Protocol | NEC |
| Serial baud rate | 115200 |
| Recorded key codes | Up 70, Down 21, Left 68, Right 67, OK 64 |
| Repeat-frame flag | `IRDATA_FLAGS_IS_REPEAT` |
| Required library | `IRremote` |

#### **4. Wiring:**

| Receiver pin | Connect to |
| --- | :---: |
| OUT / S | IO48 |
| VCC | 5V |
| GND | GND |

#### **5. Flowchart:**

Receiving and decoding are two different jobs: `IrReceiver.decode()` turns the light signal back into a frame of data, and only `decodedIRData` holds fields such as the protocol, the key code and whether it was a long press.

![](media/ir_decode_flow.png)

#### **6. Test Code:**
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

#### **7. Code Explanation:**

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

IO48 is the receiver's signal pin. The five codes are for this particular remote, not universal values; with a different model, read the codes printed on the Shell and edit these five lines, as the comment at the top warns.

**(2) decode() asks, it does not wait**

```cpp
void loop() {
  // Received a decodable frame
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    bool holding = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
```

`decode()` is non-blocking: it returns true when a complete frame has been decoded and false otherwise, so the loop keeps running with no `delay()` and key bounce is captured in full. Lesson 11 relies on that to check its timeout when no key arrives.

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

#### **8. Expected Behavior:**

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

#### **9. Troubleshooting:**

If nothing responds, check these three things in order:

(1) Are there batteries in the remote, and has the plastic tab in the battery compartment been pulled out?

(2) Is the receiver's light-sensitive face blocked by the housing? It needs to **see** the remote — a layer of tea-colored acrylic is fine, a layer of black plastic is not.

(3) Distance. IR is effective up to about 8 m indoors, but when aimed straight at strong light (sunlight or an incandescent lamp) it gets drowned out and the range falls to under 1 m.
