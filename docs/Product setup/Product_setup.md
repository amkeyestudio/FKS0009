# 2. Product Assembly

- Servo centering program: [Servo_return_to_center_90.7z](./Servo_return_to_center_90.7z) (contains both the Arduino `.ino` and the MicroPython `.py`)

## 2.1 Before You Start

Before assembling, read the following carefully — it will save you rework and damaged parts:

> **Do this before you start.** [The first item below](#21-before-you-start) centers the pan-tilt servo, which needs the board powered by USB and a program uploaded. Install the CH34x driver ([Chapter 3](../Driver%20installation/Driver_installation.md)), then the Arduino IDE and ESP32 board package ([Sections 4.2–4.3](../Arduino/00_Introduction.md)) so you can select the board and port. MicroPython users flash the firmware in [Chapter 5](../MicroPython/00_Introduction.md) and run the centering script from Thonny. USB power here is only for centering — the batteries stay out until assembly is finished (see [item 4](#21-before-you-start)).

1. **Center the pan-tilt servo first**: Power the pan-tilt servo and return it to the middle position (90°) before fitting the servo horn. If you fit it while powered but off-center, the horn angle may not match the mechanical center, and the mechanism will either fall short of its travel or bind. The gripper servo is already fitted at the factory, so it does not need centering.

- **Arduino**: the centering program is in the resource pack — wire the servo as shown below, then upload the `.ino`.
- **MicroPython**: the same archive contains `Servo_return_to_center_90.py`; run it from Thonny after flashing MicroPython ([Chapter 5](../MicroPython/00_Introduction.md)).
- ⚠️ Fit the horn only after the servo has been centered.

![](media/PRO8.png)

2. **Peel off all protective film**: Remove the film from both sides of the acrylic plates, the surface of the dot matrix display, and the motors and sensors. Left in place, it spoils the look and makes adhesive pads stick poorly.

![](./media/image-20250709092645945.png)

3. **Check the parts**: Compare what you have against the kit list. Sort screws and standoffs by size so you don't mix them up and strip the threads.
4. **Keep the power switch OFF**: You may fit the batteries before assembly and wiring, but leave the power switch OFF the whole time. Power on only after all wiring is finished and checked; keeping the batteries out until then is the safest choice.

**⚠️The kit includes the battery holders only, not the batteries; you need 6 AA cells (or two 18650 cells if you use that holder).**

## 2.2 Assembly Steps

### STEP 1: Mount the line-tracking module onto the acrylic plate

![](media/step02_plate_parts.jpg)

![](media/step03_plate_assembly.jpg)

![](media/step04_plate_done.jpg)

### STEP 2: Fit that plate onto the chassis

![](media/step05_chassis_parts.jpg)

![](media/step06_chassis_assembly.jpg)

![](media/step07_chassis_done.jpg)

### STEP 3: Install the mechanical gripper

![](media/step08_gripper_parts.jpg)

![](media/step09_gripper_assembly.jpg)

![](media/step10_gripper_done.jpg)

### STEP 4: Install the battery holder

![](media/step11_battery_box_layout.jpg)

![](media/step12_battery_box_panel.jpg)

![](media/step13_battery_box_combined.jpg)

![](media/step14_battery_box_mount.jpg)

### STEP 5: Install the standoffs

![](media/step15_battery_box_fixed.jpg)

![](media/step16_body_assembly.jpg)

![](media/step16a_body_top.jpg)

![](media/step16b_servo_side.jpg)

![](media/step17_body_done.jpg)

### STEP 6: Install the dot matrix display

![](media/step18_matrix_parts.jpg)

![](media/step19_matrix_align.jpg)

![](media/step20_matrix_done.jpg)

### STEP 7: Install the servo

- Confirm the pan-tilt is centered before fitting the horn (see [2.1, item 1](#21-before-you-start)).

![](media/step21_servo_parts.jpg)

![](media/step22_servo_assembly.jpg)

![](media/step23_servo_done.jpg)

### STEP 8: Join the display acrylic and the top acrylic

![](media/step24_battery_case_parts.jpg)

![](media/step25_battery_case_assembly.jpg)

![](media/step26_battery_case_done.jpg)

### STEP 9: Install the standoffs

![](media/step26a_bracket_parts.jpg)

![](media/step26b_standoff_assembly.jpg)

![](media/step26c_standoff_servo.jpg)

### STEP 10: Join the chassis and the top acrylic

![](media/step27_top_prep.jpg)

![](media/step28_top_assembly.jpg)

![](media/step29_top_done.jpg)

### STEP 11: Install the ultrasonic module

![](media/step30_sensor_prep.jpg)

![](media/step31_camera_align.jpg)

![](media/step32_camera_done.jpg)

### STEP 12: Route the cables in advance

- Route the cables up to the upper deck first: dot matrix, ultrasonic, line-tracking, pan-tilt servo, gripper servo, both motors and the battery. The electrical connections are left to [Section 2.3](#23-wiring-notes).

![](media/S12-1.png)

![](media/S12-2.png)

![](media/S12-3.png)

![](media/S12-4.png)

![](media/S12-5.png)

![](media/S12-6.png)

![](media/S12-7.png)

![](media/S12-8.png)

![](media/S12-9.png)

![](media/S12-11.png)

### STEP 13: Install the development board and expansion board

![](media/step36_control_parts.jpg)

![](media/step37_control_assembly.jpg)

![](media/step38_control_done.jpg)

![](media/step39_control_parts2.jpg)

![](media/step40_control_assembly2.jpg)

![](media/step41_control_camera_done.jpg)

- Installed here, everything for Lessons 1–8 is ready to run. The TinyVision AI vision camera comes standard in the kit and is used in the Lesson 9 AI-vision experiments, so do the wiring first; then follow the corresponding steps at the end ([Section 2.4](#24-lesson-specific-installation-methods)).

## 2.3 Wiring Notes

⚠️ Pin assignments follow the silkscreen on the actual boards.
⚠️ Before you start wiring, you can put the batteries you bought into the battery holder and wire everything together, but keep the power switch OFF.
⚠️ Set the power switch to OFF as shown in the figure.

![](media/2-1.png)

### 2.3.1 Physical Wiring

**Step 1: Ultrasonic module wiring**

![](media/img-20261205090513.png)

![](media/2-2.png)

**Step 2: pan-tilt servo wiring**

![](media/img-20261205090542.png)

![](media/2-3.png)

![](media/2-4.png)

**Step 3: dot matrix display wiring**

![](media/img-20261205090614.png)

![](media/2-5.png)

![](media/2-6.png)

**Step 4: Gripper servo wiring**

![](media/img-20261205090638.png)

![](media/2-7.png)

![](media/2-8.png)

**Step 5: Battery holder wiring**

![](media/img-20261205090702.png)

![](media/2-9.png)

![](media/2-10.png)

> Whether or not the battery holder already has batteries in it, the power switch must stay OFF. Power on only after all wiring is finished and checked.

**Step 6: Motor B wiring**

![](media/img-20261205090828.png)

![](media/2-11.png)

![](media/2-12.png)

![](media/2-13.png)

**Step 7: Motor A wiring**

![](media/img-20261205090836.png)

![](media/2-14.png)

![](media/2-15.png)

![](media/2-16.png)

**Step 8: Line-tracking module wiring**

![](media/img-20261205090909.png)

![](media/S12-8.png)

![](media/S12-9.png)

![](media/S12-12.png)

![](media/S12-10.png)

**Step 9: Cable management**

> The cable routing shown is only a suggestion — its purpose is to keep the wiring tidy. If you have a better way, route the cables as you see fit.

![](media/2-20.png)

![](media/2-21.png)

## 2.4 Lesson-Specific Installation Methods

### 2.4.1 Lesson 6, Experiment 2 — Soccer Competition Car Assembly

![](media/step42_arm_assembly.jpg)

![](media/step43_arm_done.jpg)

### 2.4.2 Method A Assembly for Lesson 9, Experiments 1 and 2

![](media/step44_full_overview.jpg)

![](media/step45_screen_parts.jpg)

![](media/step46_screen_semi.jpg)

### 2.4.3 Method B Assembly for Lesson 9, Experiments 3 and 4

![](media/step49_body_side.jpg)

![](media/step50_camera_module.jpg)

![](media/step51_final_with_camera.jpg)

### 2.4.4 Connecting the TinyVision AI vision camera

![](media/2-22.png)
