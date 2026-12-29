### Lesson 7: Infrared Remote Control

#### **7.1 Introduction:**

![](media/intro_10.jpg)

Your TV remote can drive this car too. Infrared remote control works by blinking an invisible light in a coded pattern each time you press a key; a receiver on the car translates it back. Experiment 1 teaches the car to hear the keys and print their codes; Experiment 2 wires the four arrow keys to the motors — press and it moves, release and it stops.

#### **7.2 Parts List:**

Parts used in this lesson:

| 17-key infrared remote ×1 | IR receiver ×1 | DRV8835 motor expansion board ×1 |
| :---: | :---: | :---: |
| ![](../media/kit_12.png) | ![](../media/ir_receiver.png) | ![](../media/kit_04.png) |
| ESP32-S3 development board ×1 | Mini tracked tank robot chassis ×1 |  |
| ![](../media/kit_03.png) | ![](../media/kit_02.png) |  |

**⚠️The receiver sits on the expansion board; everything here was installed in Chapter 2. The table is for reference only — nothing needs to be removed. The wiring notes below show how the connections are made, again for reference, so no disassembly is required. For the complete kit, see the parts list in Section 1.4.**

#### **7.3 Principle:**

![](media/principle_07_ir.svg)

An infrared remote does not send key numbers; it sends a frame of pulses encoded in time. The remote turns the key into a fixed frame, drives the IR LED, and transmits it on a 38 kHz carrier. The receiver demodulates the light back into a logic level, and the development board decodes the key.

##### **7.3.1 Modulation**

![](media/principle_07_wave.svg)

The three traces show the raw signal, the 38 kHz carrier, and the modulated output.

The raw signal is just a sequence of high and low levels representing 0s and 1s. The emitter cannot send that slow pattern straight into the air: sunlight and incandescent lamps also contain infrared, and a low-frequency signal would be lost among them.

Hence the carrier. A 38 kHz square wave is gated by the raw signal — passing while the signal is high, cut off while it is low. The receiver responds only to that 38 kHz rhythm, which is also why remote and receiver have to be a matched pair.

##### **7.3.2 Frame format**

A NEC frame has four parts: a leader (9 ms low, 4.5 ms high) marking the start, a user code identifying the device, a data code carrying the key, and an inverse data code for checking.

Bits are told apart by pulse spacing: 560 µs of high is a 0, 1690 µs of high is a 1. Decoding is simply measuring each high period. The receiver module inverts the carrier, so an emitted burst appears as a low level at the development board pin.

#### **7.4 Experiment 1: IR Receiving**

Televisions, air conditioners and toy remotes all use infrared: press a key and what leaves the remote is a burst flickering thirty-eight thousand times a second — invisible to the eye, yet the receiver decodes it into 0s and 1s. This lesson controls nothing yet; it only teaches the car to understand the remote and print the key value to the Shell.

##### **7.4.1 Expected Behavior:**

After power-on the Shell prints:

```text
IR receiver ready, point the remote at the front of the car
```

With the remote pointed at the front of the car, pressing an arrow key prints:

```text
Key code: 70 (0x46) Up
Key code: 21 (0x15) Down
Key code: 68 (0x44) Left
Key code: 67 (0x43) Right
Key code: 64 (0x40) OK / Stop
```

Holding **Up** down prints:

```text
Key code: 70 (0x46) Up
(key held, further frames are not printed)
```

![](media/P_10.png)

##### **7.4.2 Test Code:**

```python
from machine import Pin
from ir_rx.nec import NEC_8
import time

IR_RX_PIN = 48

# Remote control key codes; they may differ between batches, trust the Shell output
KEY_NAMES = {
    70: 'Up',
    21: 'Down',
    68: 'Left',
    67: 'Right',
    64: 'OK / Stop',
}

holding = False


def on_ir(data, addr, ctrl):
    # data == -1 means a long-press repeat code, any other negative value is a decode error
    global holding
    if data == -1:
        if not holding:
            print('(key held, further frames are not printed)')
            holding = True
        return

    holding = False
    if data < 0:
        return

    name = KEY_NAMES.get(data, '')
    print('Key code: {} (0x{:02X}) {}'.format(data, data, name))


ir = NEC_8(Pin(IR_RX_PIN, Pin.IN), on_ir)
print('IR receiver ready, point the remote at the front of the car')

while True:
    time.sleep_ms(100)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and the `ir_rx/ folder` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **7.4.3 Flowchart:**

Receiving and decoding are two separate things: `NEC_8` turns the light signal back into a data frame in the background, and the `data` handed to the callback `on_ir(data, addr, ctrl)` is the actual key value, with `-1` meaning the long-press repeat code.

![](media/ir_decode_flow.png)

##### **7.4.4 Code Explanation:**

**(1) Key codes belong to this remote**

```python
# Remote control key codes; they may differ between batches, trust the Shell output
KEY_NAMES = {
    70: 'Up',
    21: 'Down',
    68: 'Left',
    67: 'Right',
    64: 'OK / Stop',
}
```

`KEY_NAMES` only translates known codes into English names such as `Forward`; every remote can use different codes, so edit the keys from what the Shell prints when you change remotes. This lesson does not use the board-level library — it uses MicroPython's `ir_rx.nec` decoder directly.

**(2) Repeat codes and errors are handled separately**

```python
def on_ir(data, addr, ctrl):
    # data == -1 means a long-press repeat code, any other negative value is a decode error
    global holding
    if data == -1:
        if not holding:
            print('(key held, further frames are not printed)')
            holding = True
        return

    holding = False
    if data < 0:
        return

    name = KEY_NAMES.get(data, '')
    print('Key code: {} (0x{:02X}) {}'.format(data, data, name))
```

`on_ir(data, addr, ctrl)` is called by the library when a frame decodes; only `data` is used here. Holding an NEC key reports repeats as `data == -1`: print a hint on the first one, set `holding = True`, then return immediately so the Shell is not flooded — `global` is needed to modify it inside the callback. Other negative values are decode errors and are also dropped; a normal reading first clears `holding`. `KEY_NAMES.get(data, '')` returns an empty string for unknown codes instead of raising; the printed number is what you fill into the key constants next lesson.

**(3) Register the receiver, let the main loop idle**

```python
ir = NEC_8(Pin(IR_RX_PIN, Pin.IN), on_ir)
print('IR receiver ready, point the remote at the front of the car')

while True:
    time.sleep_ms(100)
```

`NEC_8(Pin(48, Pin.IN), on_ir)` builds the receiver: the pin is an input and decoded results go to the callback. Key presses are interrupt-driven, so the main loop never polls — `sleep_ms(100)` is enough to keep the program alive.

#### **7.5 Experiment 2: IR Remote Control Car**

![](media/intro_11.jpg)

Fit the car with a remote: press an arrow key and it drives, let go and it stops. Infrared is one-way, so the car cannot answer back — a 1.5 s timer keeps watch instead: every valid key restarts it, and with no new command before it expires the car stops by itself. This lesson hooks the four direction keys up to four actions.

##### **7.5.1 Expected Behavior:**

After power-on the Shell prints `IR remote car ready`. Press the arrow keys:

| Key | Shell output | Car |
| --- | --- | --- |
| ↑ | Forward | Both wheels forward at the same speed |
| ↓ | Backward | Both wheels reverse at the same speed |
| ← | Turn left | Left wheel reverse, right wheel forward, pivoting in place |
| → | Turn right | Left wheel forward, right wheel reverse |
| OK | Stop | Stops immediately |

About 1.5 s after you let go the car stops by itself (the Shell does not print anything further, because `car.stop_motor()` is called silently in the timeout branch).

![](media/A11.gif)

![](media/P_11.png)

##### **7.5.2 Test Code:**

```python
from machine import Pin
from ir_rx.nec import NEC_8
from mini_tracked_tank_robot import MiniTrackedTankRobot
import time

IR_RX_PIN = 48
SPEED_RUN = 180
SPEED_TURN = 180
STOP_AFTER = 1500          # Auto stop after this timeout (ms)

# Remote key codes; change them according to the Shell output if you use another remote
KEY_UP = 70
KEY_DOWN = 21
KEY_LEFT = 68
KEY_RIGHT = 67
KEY_STOP = 64

car = MiniTrackedTankRobot()
car.Motor_init()
car.stop_motor()

key = None                 # Pending key, consumed by the main loop
last_cmd = time.ticks_ms()


def on_ir(data, addr, ctrl):
    # The interrupt only records the key and the time, the main loop performs the action
    global key, last_cmd
    if data == -1:                 # Long-press repeat code: only refresh the timeout
        last_cmd = time.ticks_ms()
    elif data in (KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_STOP):
        key = data                 # Known key: store it and refresh the timeout
        last_cmd = time.ticks_ms()
    # Unknown key: ignored and the timeout is not refreshed, same as isKnownKey in the Arduino version


ir = NEC_8(Pin(IR_RX_PIN, Pin.IN), on_ir)
print('IR remote car ready')

while True:
    if key is not None:
        cmd = key
        key = None

        if cmd == KEY_UP:
            print('Forward')
            car.forward(SPEED_RUN, SPEED_RUN)
        elif cmd == KEY_DOWN:
            print('Backward')
            car.back(SPEED_RUN, SPEED_RUN)
        elif cmd == KEY_LEFT:
            print('Turn left')
            car.left(SPEED_TURN, SPEED_TURN)
        elif cmd == KEY_RIGHT:
            print('Turn right')
            car.right(SPEED_TURN, SPEED_TURN)
        elif cmd == KEY_STOP:
            print('Stop')
            car.stop_motor()

    # Stop when no valid key arrives in time, so the car does not keep running when the remote is out of range
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()

    time.sleep_ms(10)
```

:::{admonition} Note
:class: note
**⚠️Before uploading the code, upload `mini_tracked_tank_robot.py` and the `ir_rx/ folder` to the `lib/` directory on the board** (see Section 5.5), otherwise importing the library raises `ImportError`.
:::

##### **7.5.3 Flowchart:**

The main loop does two things: handle a command if there is one, and check the timeout if there is not. Neither blocks the other, so the car never stops responding while waiting for a key:

![](media/ir_car_flow.png)

##### **7.5.4 Code Explanation:**

**(1) The callback only records the key**

```python
def on_ir(data, addr, ctrl):
    # The interrupt only records the key and the time, the main loop performs the action
    global key, last_cmd
    if data == -1:                 # Long-press repeat code: only refresh the timeout
        last_cmd = time.ticks_ms()
    elif data in (KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_STOP):
        key = data                 # Known key: store it and refresh the timeout
        last_cmd = time.ticks_ms()
    # Unknown key: ignored and the timeout is not refreshed, same as isKnownKey in the Arduino version
```

The callback runs in an interrupt, so it deliberately does only two light jobs: store `key` and refresh `last_cmd`; driving motors from an interrupt is asking for trouble. `data == -1` is a long-press repeat — refresh the timer but do not repeat the action. Only the five known keys store a key and refresh the timer; unknown keys do neither, so random buttons cannot convince the car it is still connected — the same safety idea as `isKnownKey()` in the Arduino version. `key` is a mailbox between the interrupt and the main loop; `None` means no pending key.

**(2) Take the key and clear the mailbox**

```python
while True:
    if key is not None:
        cmd = key
        key = None

        if cmd == KEY_UP:
            print('Forward')
            car.forward(SPEED_RUN, SPEED_RUN)
        elif cmd == KEY_DOWN:
            print('Backward')
            car.back(SPEED_RUN, SPEED_RUN)
        elif cmd == KEY_LEFT:
            print('Turn left')
            car.left(SPEED_TURN, SPEED_TURN)
        elif cmd == KEY_RIGHT:
            print('Turn right')
            car.right(SPEED_TURN, SPEED_TURN)
        elif cmd == KEY_STOP:
            print('Stop')
            car.stop_motor()
```

When `key` is not `None`, the loop takes it and immediately resets it to `None`, so one press executes once. `forward/back/left/right` are the board library's four actions, all taking left and right wheel speeds: the first two drive both wheels the same way, the latter two reverse them to pivot. Change `SPEED_RUN/TURN` to adjust speed.

**(3) Timeout stops the car**

```python
    # Stop when no valid key arrives in time, so the car does not keep running when the remote is out of range
    if time.ticks_diff(time.ticks_ms(), last_cmd) > STOP_AFTER:
        car.stop_motor()

    time.sleep_ms(10)
```

Each iteration uses `ticks_diff()` to see how long since the last valid command; beyond `STOP_AFTER` (1500 ms) the car stops. A dead remote, an obstruction or walking out of range all look the same — no more keys — and this keeps the car from running away. `sleep_ms(10)` slows the loop enough to save power while staying responsive.

#### **7.6 Parameters:**

| Item | Parameter |
| --- | --- |
| Receiver pin | IO48 |
| Carrier frequency | 38 kHz |
| Protocol | NEC |
| Key codes | Up 70, Down 21, Left 68, Right 67, OK 64 |

#### **7.7 Wiring:**

Shared IR receiver wiring for both experiments:

| Receiver pin | Connects to |
| --- | :---: |
| OUT / S | IO48 |
| VCC | 5V |
| GND | GND |

Experiment 2 also connects the wheel motors:

| Signal | Development board GPIO |
| --- | :---: |
| Left wheel AIN / AEN | IO38 / IO21 |
| Right wheel BIN / BEN | IO40 / IO41 |

![](media/PRO14.png)

#### **7.8 Troubleshooting:**

##### **7.8.1 Experiment: IR Receiving**

(1) Running the code raises `ImportError: no module named 'ir_rx'`, which means the infrared decoding library was not saved to the board; use Thonny's **Save to board** to put the `ir_rx` folder into the `lib/` directory.

(2) Pressing keys gives no output at all in the Shell below Thonny. First check whether the remote has batteries and whether the plastic tab has been pulled out of the battery compartment — a new remote will not be powered at all until that tab is removed.

(3) If the batteries are fine and there is still no response, check whether the receiver's light-sensing face is covered by the car's shell. The code uses IO48 in `ir = NEC_8(Pin(48, Pin.IN), on_ir)`, and the receiver senses from its side, so it has to be able to **see** the remote: one layer of tinted acrylic is fine, but black plastic blocks it completely.

(4) Distance matters too: indoors, pointing straight at the front of the car, it works within about 8 m, but in direct sunlight or under an incandescent lamp the infrared is swamped, so try within 1 m first.

(5) A Shell `NameError: name 'on_ir' isn't defined` means the callback is being used to build the receiver before it has been defined, so move the function above `ir = NEC_8(...)`; an `OSError` most likely means IO48 is occupied by another program, so restart the board or move to a free pin.

##### **7.8.2 Experiment: IR Remote Control Car**

(1) After clicking **Run**, the Shell below Thonny reports `ImportError: no module named 'ir_rx'`, or cannot find `mini_tracked_tank_robot`: the library files are not on the board. Use Thonny to save the `ir_rx` folder and `mini_tracked_tank_robot.py` to `lib/` on the board and run again — leaving them only on the computer always produces this error.

(2) A Shell `OSError` most likely means the pin in `IR_RX_PIN = 48` is taken by another function, or the receiver's signal wire is not in IO48. Check first that the receiver output goes to IO48 and that power and ground are not reversed, then stop the old program that occupies pin 48 and run again.

(3) Pressing the remote does nothing at all and the Shell does not print **Forward**. This is usually a key-value mismatch: `KEY_UP = 70`, `KEY_DOWN = 21`, `KEY_LEFT = 68`, `KEY_RIGHT = 67` and `KEY_STOP = 64` are set for the supplied remote, and a different remote uses different codes. Change these `KEY_*` constants to the actual values the Shell prints.

(4) The action does not match the key — press **Up** and the car reverses. Either the left and right motor wires are swapped, or the left and right speeds are written the wrong way round in `car.forward()`. Test the motors individually the way Lesson 2 describes, confirm that channel A drives the left wheel, and then check the two arguments of the `forward/back/left/right` calls.

(5) If the range gets shorter and keys are occasionally missed, a corner of the receiver is probably hidden by the car body. It senses from its side, so it works best pointing at the remote; mount the receiver on the edge of the chassis facing forward and keep the shell from covering it.
