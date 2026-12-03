# 2. Product Setup

- Servo centering code: [Servo_return_to_center_90.7z](./Servo_return_to_center_90.7z) (contains both the Arduino `.ino` and the MicroPython `.py`)

## 2.1 Before You Start

Before assembling, read the following carefully — it will save you rework and damaged parts:

1. **Center the servos first**: Power the pan-tilt and gripper servos and return them to the middle position (90°) before fitting the horns and linkages. If you install them while powered but off-center, the horn angle may not match the mechanical center, and the mechanism will either fall short of its travel or bind.

- If you have used Arduino before, you can download the servo centering code directly, connect it following the wiring diagram, and upload the code.
- If you are new to Arduino, install the Arduino IDE first, then download the servo centering code, connect it following the wiring diagram, and upload the code.
- ⚠️ Make sure the servos are centered before installing them.

![](media/PRO8.png)

2. **Peel off all protective film**: Remove the film from both sides of the acrylic plates, the surface of the dot matrix display, and the motors and sensors. Left in place, it spoils the look and makes adhesive pads stick poorly.

![](./media/image-20250709092645945.png)

3. **Check the parts**: Compare what you have against the kit list. Sort screws and standoffs by size so you don't mix them up and strip the threads.
4. **Leave the batteries out**: Do not install batteries during assembly and wiring. Fit them only after everything has been checked.

> ⚠️ The kit does not include batteries — you need to buy them yourself!

## 2.2 Assembly Steps

### STEP 1:

![](media/step02_plate_parts.jpg)

![](media/step03_plate_assembly.jpg)

![](media/step04_plate_done.jpg)

### STEP 2:

![](media/step05_chassis_parts.jpg)

![](media/step06_chassis_assembly.jpg)

![](media/step07_chassis_done.jpg)

### STEP 3:

![](media/step08_gripper_parts.jpg)

![](media/step09_gripper_assembly.jpg)

![](media/step10_gripper_done.jpg)

### STEP 4:

![](media/step11_battery_box_layout.jpg)

![](media/step12_battery_box_panel.jpg)

![](media/step13_battery_box_combined.jpg)

![](media/step14_battery_box_mount.jpg)

![](media/step15_battery_box_fixed.jpg)

### STEP 5:

![](media/step16_body_assembly.jpg)

![](media/step16a_body_top.jpg)

![](media/step16b_servo_side.jpg)

![](media/step17_body_done.jpg)

### STEP 6:

![](media/step18_matrix_parts.jpg)

![](media/step19_matrix_align.jpg)

![](media/step20_matrix_done.jpg)

### STEP 7:

![](media/step21_servo_parts.jpg)

![](media/step22_servo_assembly.jpg)

![](media/step23_servo_done.jpg)

### STEP 8:

![](media/step24_battery_case_parts.jpg)

![](media/step25_battery_case_assembly.jpg)

![](media/step26_battery_case_done.jpg)

### STEP 9:

![](media/step26a_bracket_parts.jpg)

![](media/step26b_standoff_assembly.jpg)

![](media/step26c_standoff_servo.jpg)

### STEP 10:

![](media/step27_top_prep.jpg)

![](media/step28_top_assembly.jpg)

![](media/step29_top_done.jpg)

### STEP 11:

![](media/step30_sensor_prep.jpg)

![](media/step31_camera_align.jpg)

![](media/step32_camera_done.jpg)

### STEP 12:

![](media/step36_control_parts.jpg)

![](media/step37_control_assembly.jpg)

![](media/step38_control_done.jpg)

![](media/step39_control_parts2.jpg)

![](media/step40_control_assembly2.jpg)

![](media/step41_control_camera_done.jpg)

- Assembling up to here completes Projects 1–15 of the course. The steps below are the additional assembly required by the different projects from 16 to 20.

### STEP 13: Project 16 — DIY Soccer Competition Car Assembly

![](media/step42_arm_assembly.jpg)

![](media/step43_arm_done.jpg)

### STEP 14: Method A Assembly for Projects 17 and 18

![](media/step44_full_overview.jpg)

![](media/step45_screen_parts.jpg)

![](media/step46_screen_semi.jpg)

### STEP 15: Method B Assembly for Projects 19 and 20

![](media/step49_body_side.jpg)

![](media/step50_camera_module.jpg)

![](media/step51_final_with_camera.jpg)

## 2.3 Wiring Notes

> ⚠️ Pin assignments follow the silkscreen on the actual boards.
> ⚠️ Before you start wiring, you can put the batteries you bought into the battery holder and wire everything together, but keep the power switch OFF.
> ⚠️ Set the power switch to OFF as shown in the figure.

![](media/2-1.png)

### 2.3.1 Physical Wiring

**Step 1**

![](media/2-2.png)

**Step 2**

![](media/2-3.png)

![](media/2-4.png)

**Step 3**

![](media/2-5.png)

![](media/2-6.png)

**Step 4**

![](media/2-7.png)

![](media/2-8.png)

**Step 5**

![](media/2-9.png)

![](media/2-10.png)

> Whether or not the battery holder already has batteries in it, the power switch must stay OFF. Power on only after all wiring is finished and checked.

**Step 6**

![](media/2-11.png)

![](media/2-12.png)

![](media/2-13.png)

**Step 7**

![](media/2-14.png)

![](media/2-15.png)

![](media/2-16.png)

**Step 8**

![](media/2-17.png)

![](media/2-18.png)

![](media/2-19.png)

**Step 9: Cable Management**

> The cable routing shown is only a suggestion — its purpose is to keep the wiring tidy. If you have a better way, route the cables as you see fit.

![](media/2-20.png)

![](media/2-21.png)

**Step 10: Connecting the AI Module**

![](media/2-22.png)
