### Project 8: Servo Control

#### **1. Introduction:**

![](media/intro_08.jpg)

In the obstacle-avoidance lesson the car turned its head left and right to take a look — that turn was the work of this small servo, with the ultrasonic module mounted on a pan-tilt bracket so the sensor sweeps along with it. This lesson sweeps it on its own from 0° to 180° and back, so you can see how the angle matches the pulse width.


#### **2. Parts List:**
Parts used in this lesson:

| 9G servo (180°, with cross horn) ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The servo was already centered at 90° and installed in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Model | 9G micro servo, 180° travel |
| Signal pin | IO42 |
| Control frequency | 50 Hz (20 ms period) |
| Pulse width range | 500–2500 µs |
| Angle mapping | 500 µs ≈ 0°, 1500 µs ≈ 90°, 2500 µs ≈ 180° |
| Sweep step | One step per degree, 15 ms between steps |
| Full-travel time | About 2.7 s (180 steps × 15 ms) |

#### **4. Wiring:**

| Servo wire | Color (typical) | Connected to |
| --- | --- | --- |
| Signal | Orange / yellow | IO42 |
| Power | Red | 5V |
| Ground | Brown / black | GND |

![](media/7201.jpg)

![](media/PRO8.png)

#### **5. Schematic:**

A servo's **angle** isn't a number sent over the wire — it's the width of a HIGH pulse. One pulse arrives every 20 ms, staying HIGH for 0.5–2.5 ms, and the servo reads that duration as the target angle:

![](media/servo_pwm.png)

#### **6. Test Code:**
```cpp
#include <ESP32Servo.h>

const int PAN_SERVO_PIN = 42; // Pan-tilt servo signal
const int STEP_DELAY    = 15; // Delay per degree (ms); smaller is faster

Servo panServo;

void setup() {
  Serial.begin(115200);

  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 50 Hz, pulse width 500~2500 µs
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);

  // Return to zero
  panServo.write(0);
  Serial.println("Pan-tilt servo started, sweeping back and forth between 0° and 180°...");
  delay(1000);
}

void loop() {
  // 0° → 180°
  for (int pos = 0; pos <= 180; pos += 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 180° → 0°
  for (int pos = 180; pos >= 0; pos -= 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

#### **7. Code Explanation:**

**(1) Reserve four timers for the servo library**

```cpp
  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
```

ESP32 PWM comes from hardware timers; the servo needs 50 Hz and the motors 1 kHz, so they compete for the same resource. `allocateTimer()` reserves them before `attach()` — without it, `attach()` may fail silently and the servo sits still. Four are reserved because a pan and a claw servo will both be used later, one timer each.

**(2) 50 Hz and 500-2500 microseconds**

```cpp
  // 50 Hz, pulse width 500~2500 µs
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);
```

50 Hz is the standard 20 ms servo period; the two numbers in `attach()` are minimum and maximum pulse widths in microseconds — 0 degrees is 500 and 180 degrees is 2500, with linear interpolation between. They depend on the model: a 9G servo hitting its mechanical stop clicks, so narrow the range to 600/2400.

**(3) Home the servo at power-on**

```cpp
  // Return to zero
  panServo.write(0);
  Serial.println("Pan-tilt servo started, sweeping back and forth between 0° and 180°...");
  delay(1000);
```

`write(0)` sets a known starting point; without it, the servo stays wherever it was when powered down. `write()` sets a target and returns immediately — the servo turns on its own, so add a delay after large jumps. `write(90)` is only the pulse midpoint; whether that is straight ahead depends on how the horn was fitted. Re-center mechanically instead of fudging the angle, or lesson 4's left and right readings stay biased.

**(4) Sweep one degree at a time**

```cpp
  // 0° → 180°
  for (int pos = 0; pos <= 180; pos += 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

A direct `write(180)` makes the servo rush to the target and the pan, loaded with the ultrasonic sensor, shakes the bracket. One degree per step with 15 ms between commands takes about 2.7 s and looks steady. Below 10 ms the servo cannot keep up and judders — the delay changes how often you command it, not the motor's real speed. The half-second pauses at each end let the last step finish and the shaking settle; the return sweep is symmetric.

#### **8. Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Snaps to 0° (facing right), settles after a slight jitter |
| 0° → 180° | Sweeps in about 2.7 s, the ultrasonic sensor moving from right to left |
| At 180° | Pauses for 0.5 s |
| 180° → 0° | Sweeps back in the same 2.7 s |
| Loop | Repeats continuously |

![](media/A8.gif)

#### **9. Troubleshooting:**

(1) The servo doesn't move at all at power-on: first check that the signal wire is on IO42. Wrong pin or no connection means no PWM, so no movement. If the Serial Monitor keeps restarting too, `allocateTimer()` is most likely missing and the timers are competing with the motor PWM.

(2) It moves in jerks: `STEP_DELAY` is too small and the servo can't keep up. Set it to at least 15 ms; below 10 ms it will stutter.

(3) It turns back after only half the sweep: a loop condition is wrong. If the 180 in `for (int pos = 0; pos <= 180; pos += 1)` was changed to 90, you only get half a sweep.

(4) It buzzes continuously at either end: it's stalled against a mechanical stop. Current can exceed 700 mA and drag down the whole car's 5V. Change the 500/2500 in `attach()` to 600/2400 and try again.
