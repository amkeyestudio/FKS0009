### Project 9: Gripper Control and Grabbing

#### **1. Introduction:**

![](media/intro_09.jpg)

There's a gripper on the front of the car: two 3D-printed fingers driven by a 9G servo, with only two poses — closed at 70°, open at 160° — and the object grabbing and ball kicking later on both rely on those two angles. Run it open and closed a few times with nothing in the jaws, see what opening each angle gives, then try holding something.


#### **2. Parts List:**
Parts used in this lesson:

| Large mechanical gripper (partly assembled) ×1 | 9G servo (180°, with cross horn) ×1 |
| :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_13.png) |
| DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_04.png) | ![](../media/kit_03.png) |
> ⚠️ **The gripper was already installed in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Signal pin | IO11 |
| Control frequency | 50 Hz |
| Pulse width range | 500–2500 µs |
| Grip angle | 70° |
| Open angle | 160° |
| Open/close step | One step per degree, 15 ms between steps |
| One-way time | About 1.35 s (90 steps × 15 ms) |

#### **4. Wiring:**

| Servo wire | Color (typical) | Connected to |
| --- | --- | --- |
| Signal | Orange / yellow | IO11 |
| Power | Red | 5V |
| Ground | Brown / black | GND |

![](media/7201.png)

![](media/PRO9.png)

#### **5. Flowchart:**

The gripper has no branches, just a four-beat loop: open, wait, close, wait. The waits decide whether the movement is easy to see.

![](media/gripper_flow.png)

#### **6. Test Code:**
```cpp
#include <ESP32Servo.h>

const int CLAW_SERVO_PIN = 11; // Gripper servo signal
const int STEP_DELAY     = 15; // Delay per degree (ms), smaller is faster

Servo clawServo;

void setup() {
  Serial.begin(115200);

  // Allocate hardware timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // 50 Hz, pulse width 500~2500 µs
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);

  // Start closed at 70°
  clawServo.write(70);
  Serial.println("Gripper servo started, opening and closing repeatedly between 70° and 160°...");
  delay(1000);
}

void loop() {
  // 70° → 160°
  for (int pos = 70; pos <= 160; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 160° → 70°
  for (int pos = 160; pos >= 70; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

#### **7. Code Explanation:**

**(1) Two constants**

```cpp
const int CLAW_SERVO_PIN = 11; // Gripper servo signal
const int STEP_DELAY     = 15; // Delay per degree (ms), smaller is faster
```

- Compared with Lesson 8's pan-tilt servo, only the pin changes: 42 for the pan-tilt, 11 for the gripper.
- `STEP_DELAY` is still 15, so the degree-by-degree speed is unchanged.

**(2) All four timers go to the servos**

```cpp
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
```

- These four lines are in `setup()`. The ESP32-S3 has four hardware timers in total; assign all of them to the servo library before `attach()` so they don't compete with the motors' LEDC.
- Attach without allocating and the servo may jitter or simply not move.

**(3) 50 Hz and 500–2500 µs**

```cpp
  clawServo.setPeriodHertz(50);
  clawServo.attach(CLAW_SERVO_PIN, 500, 2500);
```

- 50 Hz is the standard servo period: one 20 ms frame, with the HIGH width deciding the angle. The three arguments of `attach()` are the pin, the minimum pulse width and the maximum.
- Lesson 4's pan-tilt, Lesson 8 and this lesson all drive the same 9G servo with the same 500–2500 µs range; not reaching the extreme angles is a matter of mechanical travel, not of the pulse width being too narrow.

**(4) Write 70° at power-on**

```cpp
  clawServo.write(70);
```

- The gripper's mechanics decide it: **at 70° the two fingers are closest, at 160° they are widest open**. So 70° is the gripping position, not 0°.
- Power-on writes 70° rather than 0° because 0° pushes the fingers onto a dead point, leaving the gears straining and eventually stripping them. For the same reason, never force the fingers by hand while powered — the gears are under load and teeth can break. To check mechanical travel, cut the power first: with no torque you can move the fingers freely.

**(5) 70° → 160°: opening one degree at a time**

```cpp
  for (int pos = 70; pos <= 160; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
```

- Add 1° each round and pause 15 ms after each write; 90 steps take about 1.35 seconds. The pan-tilt moves slowly to avoid wobbling; the gripper opens slowly to **give the ball time to roll into the fingers** — a direct `write(160)` snaps the jaws open with a "pop" and stops before the ball has arrived.
- `delay(15)` isn't "waiting for the servo to arrive" — the servo moves itself. It puts a gap between each degree's PWM update; issue commands too fast and the servo jitters.

**(6) 160° → 70°: closing one degree at a time**

```cpp
  for (int pos = 160; pos >= 70; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
```

- The return is exactly symmetrical, only reversed: `pos` steps from 160 down to 70 with the same `write()` and `delay(STEP_DELAY)` each round.
- Closing slowly also gives the ball time to settle — close quickly and it gets flicked away, or you clamp on empty air.
- Gripping force comes from the servo's stall torque, not the angle: once the ball is held, writing 70° and writing 65° apply the same force — both end in a stall. Don't lower the angle to "grip tighter"; push it too far and all you get is stripped gears.

**(7) Two 500 ms pauses**

```cpp
  delay(500); // Pause 0.5 s
```

- Half a second at full open and another at full close make the movement easy to follow.
- One cycle = 750 + 500 + 750 + 500 = 2.5 seconds, or 24 open-close cycles a minute.
- This lesson only verifies the mechanism; its real use is "grip → lift → release". Lessons 16 and 17 bring the gripper into actual tasks — once it has grabbed something it moves on to the next step instead of swinging back and forth.

#### **8. Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Closes to 70°, fingers fully together |
| 70° → 160° | Opens in about 1.35 s |
| At 160° | Pauses for 0.5 s |
| 160° → 70° | Closes in about 1.35 s |
| Loop | Repeats continuously |

![](media/A9.gif)

#### **9. Troubleshooting:**

(1) The fingers don't move at all at power-on: first check that the gripper servo's signal wire is on IO11 — wrong pin or no connection and nothing moves. If the Serial Monitor restarts too, `allocateTimer()` is missing and the timers have been taken over by the motor PWM.

(2) The fingers open too wide to hold anything: reduce the open angle from 160 to something like 150 — a smaller opening actually grips more securely. Don't take the grip angle below 65; at the mechanical limit the servo strains and heats up.

(3) The jaws snap shut with a **pop** and the ball flies away: the degree-by-degree sweep was replaced by a direct `write(70)`. That 1.35-second interval is what gives the ball time to roll into the fingers, so don't set `STEP_DELAY` to 0.

(4) The fingers buzz at a certain angle: they're stalled. Cut the power and move them by hand to check the mechanical travel, then pull 70 or 160 back a few degrees.
