### Project 6: Line-Tracking Sensor

#### **1. Introduction:**

Turn the Mini Tracked Tank V4.0 over and you'll find five small black blocks along the side that faces the ground, each hiding a pair of infrared tubes: one shines down, the other watches the light that bounces back — white reflects, black swallows it. No driving yet: just print the five channels to the serial port and watch black and white become 0s and 1s.


#### **2. Parts List:**
Parts used in this lesson:

| Mini tracked tank robot bottom assembly ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: |
| ![](../media/kit_02.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | 5-channel IIC line-tracking sensor module ×1 |
| ![](../media/kit_03.png) | ![](../media/kit_39.png) |

⚠️ **This sensor was already fixed in place and wired when the chassis was assembled in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**

#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Expansion chip | PCF8574, I2C to 8-bit parallel |
| I2C address | 0x20 (A2, A1 and A0 all tied to ground) |
| SDA / SCL | IO8 / IO9 |
| Bus speed | 400 kHz (fast mode) |
| Channels used | 5: P4 P0 P1 P2 P3 (left → right) |
| Logic level | 0 when over a black line, inverted to 1 in code |
| Print period | 200 ms |

#### **4. Wiring:**

| Signal | Controller GPIO | Notes |
| --- | :---: | --- |
| SDA | IO8 | Shared with the dot matrix DIN; the dot matrix is not used in this lesson |
| SCL | IO9 | Shared with the dot matrix CLK; the dot matrix is not used in this lesson |
| VCC | 5V | Supplied by the expansion board |
| GND | GND | Common ground |

![](media/PRO6.png)

#### **5. Flowchart:**

The read takes only three steps, but bit order and inversion are the two easiest things to get wrong:

![](media/track_read_flow.png)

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

#### **7. Code Explanation:**

**(1) The five channels are not in pin order**

```cpp
#define OUTA P4  // Far left
#define OUTB P0  // Left
#define OUTC P1  // Center
#define OUTD P2  // Right
#define OUTE P3  // Far right
```

The leftmost sensor is wired to P4; only then do P0-P3 follow, because of the expansion board's routing. Treating P0-P4 as left-to-right shifts every channel by one position and the car runs off the line in lesson 7.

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

PCF8574 pins are quasi-bidirectional: output drives strongly, but an input must first be written high to release the line so the external circuit can pull it low. `pinMode(pin, INPUT)` does that — miss any of the five and you read all zeros, which looks like 'all sensors on the line' but is really you holding the pins yourself. `Wire.begin()` uses the default IO8/IO9, shared with the matrix; lesson 15 puts both in one sketch and must hand the bus back and forth. `setClock(400000)` runs at the PCF8574's maximum, cutting one byte read from about 0.9 ms to about 45 microseconds, fast enough for a moving car.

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

#### **8. Expected Behavior:**

After power-on the Serial Monitor prints a line every 200 ms; the five numbers correspond to the five sensors from left to right:

```text
A:0  B:0  C:1  D:0  E:0
A:0  B:1  C:1  D:0  E:0
A:0  B:1  C:0  D:1  E:0
A:1  B:1  C:1  D:1  E:1
```

With the car on white paper all five read 0; with a finger or a piece of black tape under one sensor that position reads 1; with the whole row over a black line all five read 1.

![](media/C_06.png)

#### **9. Troubleshooting:**

(1) All five numbers in the Serial Monitor stay at 0, unchanged by a finger: first check that the line-tracking board's 4P plug is fully seated, then check whether SDA / SCL are reversed. `Wire.begin()` uses IO8/IO9; reversing them won't damage the board, but you won't read a single byte.

(2) Readings occasionally jump: the sensors sit too high or the ambient light is too strong. Line tracking relies on reflected light; keep the sensors 5–8 mm above the floor. Direct noon sunlight makes them read white constantly, so move into the shade and try again.

(3) All five are 0 or all five are 1: all 0 means no power or I2C failed to start; all 1 means all five channels are over a black line, or the sensors are so close to the floor that they're touching it.
