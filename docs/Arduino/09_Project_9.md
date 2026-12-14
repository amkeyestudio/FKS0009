### Project 9: Gripper Control and Grabbing

#### **1. Introduction:**

![](media/intro_09.jpg)

There's a gripper on the front of the car: two 3D-printed fingers driven by a 9G servo, with only two poses — closed at 65°, open at 125° — and the object grabbing and ball kicking later on both rely on those two angles. Run it open and closed a few times with nothing in the jaws, see what opening each angle gives, then try holding something.


#### **2. Parts List:**
Parts used in this lesson:

| Large mechanical gripper (partly assembled) ×1 | 9G servo (180°, with cross horn) ×1 |
| :---: | :---: |
| ![](../media/kit_08.png) | ![](../media/kit_13.png) |
| DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The gripper was already installed in Chapter 2. This table is for reference only — do not remove it. The wiring notes below only show how the connections are made, for reference; no disassembly is needed. For the full parts list, see 1.4 Kit List.**
#### **3. Parameters:**
| Item | Parameter |
| --- | --- |
| Signal pin | IO11 |
| Control frequency | 50 Hz |
| Pulse width range | 500–2500 µs |
| Grip angle | 65° |
| Open angle | 125° |
| Open/close step | One step per degree, 15 ms between steps |
| One-way time | About 0.9 s (60 steps × 15 ms) |

#### **4. Wiring:**

| Servo wire | Color (typical) | Connected to |
| --- | --- | --- |
| Signal | Orange / yellow | IO11 |
| Power | Red | 5V |
| Ground | Brown / black | GND |

![](media/7201.jpg)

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

  // Start closed at 65°
  clawServo.write(65);
  Serial.println("Gripper servo started, opening and closing repeatedly between 65° and 125°...");
  delay(1000);
}

void loop() {
  // 65° → 125°
  for (int pos = 65; pos <= 125; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s

  // 125° → 65°
  for (int pos = 125; pos >= 65; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
}
```

#### **7. Code Explanation:**

**(1) Home at 65 degrees, not 0**

```cpp
  // Start closed at 65°
  clawServo.write(65);
```

The mechanism makes 65 degrees the closest the jaws can close; below that they hit a hard stop. Writing 0 keeps the gears pushing against the stop and strips them over time. Do not force the jaws by hand while powered — check the mechanical range with the power off. The timer setup and pulse range are the same as lesson 8's pan servo; only the pin changes.

**(2) Open slowly so the ball can roll in**

```cpp
  // 65° → 125°
  for (int pos = 65; pos <= 125; pos += 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

One degree per step, 15 ms apart, takes about 0.9 s for 60 degrees. The delay is not waiting for the servo to arrive — it moves by itself — it gives the ball time to roll into the claw. A direct `write(125)` snaps the jaws open before the ball is in place; commanding too fast also makes the servo shake.

**(3) Close slowly; grip comes from torque, not angle**

```cpp
  // 125° → 65°
  for (int pos = 125; pos >= 65; pos -= 1) {
    clawServo.write(pos);
    delay(STEP_DELAY);
  }
  delay(500); // Pause 0.5 s
```

The return is equally slow so the ball is not flicked out or missed. Gripping force comes from the servo's stall torque, not the commanded angle: writing 65 or 60 gives the same force once the ball is trapped. Pushing the angle lower only strips the gears. The half-second pauses at each end simply make the motion visible.

#### **8. Expected Behavior:**

| Stage | Behavior |
| --- | --- |
| At power-on | Closes to 65°, fingers fully together |
| 65° → 125° | Opens in about 0.9 s |
| At 125° | Pauses for 0.5 s |
| 125° → 65° | Closes in about 0.9 s |
| Loop | Repeats continuously |

![](media/A9.gif)

#### **9. Troubleshooting:**

(1) The fingers don't move at all at power-on: first check that the gripper servo's signal wire is on IO11 — wrong pin or no connection and nothing moves. If the Serial Monitor restarts too, `allocateTimer()` is missing and the timers have been taken over by the motor PWM.

(2) The opening isn't wide enough to cup the object: raise the open angle from 125, say to 135 — a wider opening is easier to catch something with; above 150 the two fingers reach the open limit and the servo strains. The grip angle of 65 is already at the mechanical limit: if the hold is weak, the servo lacks torque rather than the angle being too large, and pushing it lower only heats the servo and risks stripped gears.

(3) The jaws snap shut with a **pop** and the ball flies away: the degree-by-degree sweep was replaced by a direct `write(65)`. That 0.9-second interval is what gives the ball time to roll into the fingers, so don't set `STEP_DELAY` to 0.

(4) The fingers buzz at a certain angle: they're stalled. Cut the power and move them by hand to check the mechanical travel, then pull 65 or 125 back a few degrees.
