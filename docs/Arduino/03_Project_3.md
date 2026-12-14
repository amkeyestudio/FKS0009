### Project 3: Ultrasonic Distance Measurement

#### **1. Introduction:**

![](media/intro_03.jpg)

A bat in a pitch-dark cave shouts and listens for the echo to tell whether a wall is ahead. An ultrasonic module does the same thing with a sound too high for human ears to hear: 40 kHz. This lesson does no judging and no obstacle avoidance — it simply reads the distance steadily and prints a line to the serial port every second.


#### **2. Parts List:**
The parts used in this lesson:

| Ultrasonic module ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_05.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The ultrasonic module was already installed together with the pan-tilt in Chapter 2. This table is for reference only — nothing needs to be removed; the wiring notes below merely show how the connections are made, again for reference, so no assembly or disassembly is required. For the complete parts list, see the kit list in Section 1.4.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Module | HC-SR04 ultrasonic distance measurement module |
| Trig (trigger pin) | IO13 |
| Echo (echo pin) | IO12 |
| Trigger pulse width | 10 µs |
| Valid measuring range | 2–300 cm (out of range → 0) |
| Measurement cycle | 1000 ms |
| Debug serial | 115200 |


#### **4. Wiring:**

| Ultrasonic pin | Controller GPIO |
| --- | :---: |
| Trig | IO13 |
| Echo | IO12 |

> **Note**: the components in the wiring diagram serve only to illustrate the connections. In practice you do not need to open up the ultrasonic module's housing.

![](media/HC-SR04.png)

#### **5. Schematic:**

A single measurement is built from three timed stages, and the width of the Echo pulse is the **round-trip time of the sound**:

![](media/ultrasonic_flow.png)

#### **6. Test Code:**
```cpp
// Ultrasonic module pins
const int trigPin = 13;  // Trigger, IO13
const int echoPin = 12;  // Echo, IO12

// Measurement variables
long duration;   // Round-trip time (µs)
int distance;    // Distance (cm)

void setup() {
  // Baud rate 115200
  Serial.begin(115200);
  
  pinMode(trigPin, OUTPUT); // Trig output
  pinMode(echoPin, INPUT);  // Echo input
}

void loop() {
  // Pull low first for a clean start level
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 10 µs high pulse triggers emission
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Echo HIGH pulse width is the round-trip time
  duration = pulseIn(echoPin, HIGH);

  // Speed of sound 0.034 cm/µs, divide by 2 to remove the return trip
  distance = duration * 0.034 / 2;
    
  // Measuring range 2~300 cm, set 0 if out of range
  if(distance < 2 || distance > 300){
    distance = 0;
  }

  // Serial output
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // Measure once per 1 s
  delay(1000);
}
```

#### **7. Expected Behavior:**

With the Serial Monitor open (baud rate 115200), a distance value is printed once per second in the form **Distance: XX cm**:

- With nothing ahead or a distance beyond 300 cm, it shows **Distance: 0 cm**;
- With a hand or a book moved in front of the car, the value follows the distance, falling as the object comes closer and rising as it moves away.

![](media/C_03.png)

#### **8. Code Explanation:**

**(1) A 10 microsecond high pulse is the trigger**

```cpp
  // Pull low first for a clean start level
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 10 µs high pulse triggers emission
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
```

The module emits eight 40 kHz pulses when Trig stays high for at least 10 microseconds. The 2 microsecond low before that is not filler: the pin's level at the end of the previous reading is uncertain, and pulling it low gives the module a clean starting edge.

**(2) pulseIn() measures the round-trip time**

```cpp
  // Echo HIGH pulse width is the round-trip time
  duration = pulseIn(echoPin, HIGH);

  // Speed of sound 0.034 cm/µs, divide by 2 to remove the return trip
  distance = duration * 0.034 / 2;
```

`pulseIn()` waits for Echo to go high, then counts how many microseconds it stays high; with no echo it returns 0 after a one-second timeout. That wait is blocking — with nothing ahead, the main loop stalls for a full second. Sound travels about 0.034 cm per microsecond, but the wave makes a round trip, so multiply and then divide by 2 for the one-way distance (10 cm is about 588 microseconds).

**(3) Out-of-range readings become 0 — exclude it next lesson**

```cpp
  // Measuring range 2~300 cm, set 0 if out of range
  if(distance < 2 || distance > 300){
    distance = 0;
  }
```

The module is specified for 2-300 cm; values outside that range (a phantom distance with no echo, or 0.5 cm against a wall) are not trustworthy, so the code reports 0. The avoidance program in the next lesson must exclude 0 before treating it as an obstacle, or an empty road will trigger avoidance.

#### **9. Troubleshooting:**

(1) The value drops as your hand approaches and rises as it moves away, with fairly steady readings — distance measurement is working.

(2) The reading stays at 0: unplug the 4P connector and reseat it, checking it is not reversed and is pushed all the way in; if it is still 0, check whether Trig and Echo are swapped.

(3) The value jumps around: check whether something is in the way during a measurement cycle, or whether the surroundings are too noisy.
