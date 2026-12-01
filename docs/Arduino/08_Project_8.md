### Project 8: Servo Control

#### **1. Introduction:**

![](media/intro_08.jpg)

In the obstacle-avoidance lesson the car turned its head left and right to take a look — that turn was the work of this small servo, with the ultrasonic module mounted on a pan-tilt bracket so the sensor sweeps along with it. This lesson sweeps it on its own from 0° to 180° and back, so you can see how the angle matches the pulse width.


#### **2. Parts List:**
Parts used in this lesson:

| 9G servo (180°, with cross horn) ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_13.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |
> ⚠️ **The servo was already centered at 90° and installed in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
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

![](media/7201.png)

![](media/PRO8.png)

#### **5. Flowchart:**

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

**(1) Two constants and a servo object**

```cpp
const int PAN_SERVO_PIN = 42; // Pan-tilt servo signal
const int STEP_DELAY    = 15; // Delay per degree (ms); smaller is faster

Servo panServo;
```

- Pin 42 carries the pan-tilt servo's signal; `Servo panServo;` declares the object and every command goes through it.
- `STEP_DELAY` is how long each step pauses during the degree-by-degree sweep — 15 ms found by trial, and both loops below use it.

**(2) The four `allocateTimer` lines are not optional**

```cpp
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
```

- These four lines sit in `setup()` before `attach()`. ESP32 PWM comes from hardware timers; the servo wants 50 Hz and the motors 1 kHz, both competing for the same pool. `allocateTimer()` reserves all four timers for the servo library; without them `attach()` may fail — a servo that never moves with no error in the Serial Monitor.
- Handing over all four looks wasteful, but later two servos (pan-tilt + gripper) run together, each consuming a timer, so reserving them up front saves trouble.

**(3) `setPeriodHertz(50)` and the two `attach()` numbers**

```cpp
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_SERVO_PIN, 500, 2500);
```

- 50 Hz means a 20 ms period, the standard for all analogue servos. The last two arguments of `attach()` are the lower and upper pulse widths in microseconds: 0° maps to 500 µs, 180° to 2500 µs, linear in between. The library does the maths, so `write()` takes only an angle.
- Those two numbers depend on the servo model. With a 9G servo 500/2500 sometimes hits the mechanical stop with a "tick-tick" stall sound; narrow them to 600/2400 and try again.

**(4) Return to zero at power-on**

```cpp
  panServo.write(0);
```

- `write(0)` moves the pan-tilt to one end first, giving the sweep a defined starting point. Without it the servo stays where it was when power was cut, so the first sweep starts from an unknown position.
- `write()` only gives a target and returns immediately while the servo moves there on its own; after every large jump you must add a `delay()`, or the next command will overwrite a move that hasn't finished.
- `write(90)` only moves the servo to the pulse-width midpoint; whether that is "straight ahead" depends on how the horn was fitted. If the assembly is off, re-center it as described in Chapter 2 instead of fudging the angle in code — otherwise the Lesson 4 left/right distances stay biased.

**(5) 0° → 180°: one degree at a time**

```cpp
  for (int pos = 0; pos <= 180; pos += 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
```

- A direct `write(180)` sends the servo racing to the target; with the ultrasonic module still on the pan-tilt the inertia makes the bracket wobble badly. One degree per step with 15 ms pauses takes about 2.7 s for the full 180°, runs smoothly, and makes it easy to see by eye how angle and direction correspond.
- Lowering `STEP_DELAY` speeds it up, but below 10 ms the servo cannot keep up and starts to stutter. Its real speed is set by the internal motor; the delay only changes how densely you issue commands, not how fast the servo moves.

**(6) 180° → 0°: sweeping back**

```cpp
  for (int pos = 180; pos >= 0; pos -= 1) {
    panServo.write(pos);
    delay(STEP_DELAY);
  }
```

- The return loop mirrors the outbound one: `pos` runs from 180 down to 0 by −1, with the same `write()` and `delay(STEP_DELAY)` at each step.
- It is exactly symmetrical, only reversed; together the two loops complete one round trip.

**(7) Two 500 ms pauses**

```cpp
  delay(500); // Pause 0.5 s
```

- Half a second at each end lets the servo finish its last step and lets the ultrasonic module stop swinging.
- One cycle = 2.7 + 0.5 + 2.7 + 0.5 ≈ 6.4 seconds.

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
