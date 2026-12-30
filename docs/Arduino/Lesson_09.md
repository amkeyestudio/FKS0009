### Lesson 9: TinyVision AI vision camera Introduction

#### **9.1 Introduction:**

![](media/lesson_intro_09.jpg)

Until now the car has felt its way with sound. From here it truly sees. The TinyVision AI vision camera on the pan-tilt has its own processor and returns a short fixed-format string instead of a picture — RED, LINE, FACE, QR or CARD. Six experiments, six superpowers: sort by color (Lesson 10), follow a line by sight (Lesson 11), chase a face (Lesson 12), read QR task cards (Lesson 13), sing and dance (Lesson 14), and drive by traffic cards (Lesson 15).

#### **9.2 Parts List:**

Parts used in this lesson:

| TinyVision AI vision camera ×1 | 9G servo (180°, with cross horn) ×1 | Large mechanical gripper (partially assembled) ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_09.jpg) | ![](../media/kit_13.png) | ![](../media/kit_08.png) |
| 8×16 LED dot matrix display ×1 | DRV8835 motor expansion board ×1 | ESP32-S3 development board ×1 |
| ![](../media/kit_06.png) | ![](../media/kit_04.png) | ![](../media/kit_03.png) |

**⚠️The red and yellow building blocks used in this course and the four traffic cards for Lesson 15 need to be prepared by yourself (print the traffic cards yourself)! The camera mounting differs by experiment: Lessons 10 and 11 use Mounting A (lens faces the ground), Lessons 12, 13, 14 and 15 use Mounting B (lens faces forward). Refit it according to the installation chapter before switching experiments. See the full parts list in Section 1.4.**

**Mounting A:**

![](media/A-1.png)

![](media/A-2.png)

![](media/A-3.png)

![](media/A-4.png)

![](media/IMG_9076.jpg)

![](media/A-6.png)

TX must cross over to RX: a serial link has one talker and one listener, so the transmitting pin on one end goes to the receiving pin on the other. Wired TX-to-TX, two transmitters drive against each other and both receivers float, so neither direction delivers data and every `setMode()` call fails. The tell-tale sign is the serial monitor showing **sent -> MODE:COLOR** with no response.

Lessons 12, 13, 14 and 15 switch to Mounting B: the module stays on the pan-tilt and `setup()` turns the servo to 90° to level the lens, after which it no longer moves; the lens faces forward and you hold the target up to it. The UART wiring is identical for both mountings, so nothing needs rewiring when the orientation changes.

**Mounting B:**

![](media/A-1.png)

![](media/B-2.png)

![](media/IMG_9095.jpg)

![](media/B-3.png)

#### **9.3 Principle:**

![](media/principle_09_vision.png)

Lesson 9 does not use a bare camera but a TinyVision AI vision camera with its own algorithms: camera, processor and screen on one board. Recognition happens inside the module; the development board only sends commands and reads results.

##### **9.3.1 Division of labour**

The development board does three things: pick a mode, send the command, parse the returned string. Image capture and recognition run on the module — the ESP32-S3 already handles the dot matrix, motors and servos, and adding image processing on top would drop it to single-digit frame rates.

The module has five algorithms, one command each: `color` recognizes colors and returns `COLOR:RED`; `line` finds the black line and returns `LINE:offset,angle,valid`; `face` finds a face and returns `FACE:x,y`; `qr` reads a QR code and returns `QR:content`; `card` reads a traffic card and returns `CARD:card`. Every reply is a fixed-format string that the development board splits on the colon. Color mode is the most direct: pixels are classified by color and the dominant one in the region is returned.

#### **9.4 Parameters:**

| Item | Parameter |
| --- | --- |
| Module | TinyVision AI vision camera |
| Communication | Hardware serial 2, 9600 8N1 |
| Development board RX / TX | IO18 / IO17 |
| Recognition modes | `color` / `line` / `face` / `qr` / `card` |
| Reply format | `COLOR:color` / `LINE:offset,angle,valid` / `FACE:x,y` / `QR:content` / `CARD:card` |
| Traffic card contents | `STRAIGHT` / `LEFT` / `RIGHT` / `UTURN` |
| pan-tilt angle | 90° (fixed, does not take part in following) |

#### **9.5 Wiring:**

In Lessons 10–15 the module sits on the pan-tilt at a fixed 90 degrees and does not turn with the servo; only the lens direction changes. Lessons 10 and 11 use Mounting A with the lens facing the ground; Lessons 12, 13, 14 and 15 use Mounting B with the lens facing forward. Refit the module as described in the installation chapter before switching experiments. The UART wires connect to the header on the right side of the expansion board and need no rewiring when the orientation changes.

| Vision module | Development board | Description |
| --- | :---: | --- |
| TX | IO18 | Module sends, development board receives |
| RX | IO17 | Development board sends, module receives |
| VCC | 5V | Module power |
| GND | GND | Must share a common ground |

| Signal | Development board GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |
| dot matrix CLK / DIN | IO9 / IO8 |
| pan-tilt servo | IO42 |
| Gripper servo | IO11 |

```{toctree}
:maxdepth: 1
:caption: Experiments

Lesson_10
Lesson_11
Lesson_12
Lesson_13
Lesson_14
Lesson_15
```
