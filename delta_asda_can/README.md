# delta_asda_can

Control **Delta ASDA** servo drives (A2 / A3 / B3) over **CANopen** from an **ESP32** or a **Teensy 4.0 / 4.1**: homing to a sensor, speed, acceleration and deceleration, pulses per rotation, and absolute position moves. Several drives can share one bus, each addressed by its node ID.

> **Precompiled library.** The implementation ships as compiled archives; the source code is not included. Using it requires a licence key, see [LICENSE](LICENSE).

## Supported boards

| Board | Archive | Toolchain it was built with |
|---|---|---|
| ESP32 | `src/esp32/libdelta_asda_can.a` | Arduino-ESP32 core **2.0.9** |
| Teensy 4.0 / 4.1 | `src/imxrt1062/libdelta_asda_can.a` | Teensyduino (gcc 11.3.1) |

Other boards are not supported by this precompiled build.

## Requirements

- A CAN transceiver between the board and the drive's CAN port (for example SN65HVD230 or TJA1050 on ESP32; the Teensy needs one on its CAN pins too)
- Drive and bus set to the same bit rate: **500 kbit/s** by default (`DELTA_BAUDRATE`)
- For the examples:
  - **Teensy:** `FlexCAN_T4` (included with Teensyduino)
  - **ESP32 with `<CAN.h>`:** the **CAN** library by Sandeep Mistry (Library Manager)
  - **ESP32 built-in TWAI:** no extra library needed

## Install

1. Download this repository (**Code → Download ZIP**, or `git clone https://github.com/athunsunilkumar/Arduino-Libraries`).
2. Copy the `delta_asda_can` folder into your `Documents\Arduino\libraries` folder.
3. Restart the Arduino IDE. The examples are under **File → Examples → delta_asda_can**.

Keep only one `delta_asda_can` library installed, otherwise the two will clash.

## Connecting to the CAN bus

`begin()` takes a device ID used for licensing, and one of these ways to reach the bus:

| Call | When to use it |
|---|---|
| `asda.begin(can2, "MOTOR001")` | Teensy: pass a started `FlexCAN_T4` object (CAN1, CAN2 or CAN3) |
| `asda.begin(CAN, "MOTOR001")` | Pass a started `<CAN.h>` object |
| `asda.begin(tx_pin, rx_pin, "MOTOR001")` | ESP32: the library starts the built-in TWAI driver on these pins |
| `asda.begin("MOTOR001")` | ESP32: you already started the TWAI driver yourself |
| `asda.begin(can_send, "MOTOR001")` | Your own send function, with any CAN library |

On first run the library asks for a licence key on `Serial`.

## Quick example (ESP32, built-in TWAI)

```cpp
#include <delta_asda_can.h>
#define MOTOR_ID 0x01

delta_asda_can asda;

void setup() {
  Serial.begin(115200);
  asda.begin(26, 27, "MOTOR001");          // TX = GPIO 26, RX = GPIO 27, 500 kbit/s
  asda.set_pulse_per_rotation(MOTOR_ID, 1000);
  asda.homing_motor(MOTOR_ID, 20, 1);      // home to the sensor: speed, acceleration
}

void loop() {
  delta_can_frame_t frame;
  while (asda.read(frame)) {
    // the drive sends 07 16 on 0x180 + node ID when homing is complete
    if ((frame.id >> 4) == 0x18 && (frame.id & 0x7F) == MOTOR_ID &&
        frame.buf[0] == 0x07 && frame.buf[1] == 0x16) {
      asda.set_ready(MOTOR_ID);
      asda.set_speed(MOTOR_ID, 1000000);
      asda.set_acc(MOTOR_ID, 100);
      asda.set_decc(MOTOR_ID, 100);
      asda.send_position(MOTOR_ID, 5000);   // absolute position
      asda.start_motor(MOTOR_ID);
    }
  }
}
```

Three complete examples are included: one that picks the CAN library for the board automatically, one for ESP32 with `<CAN.h>`, and one for Teensy with `FlexCAN_T4`. Each lets you type a position as `*1000#` in the Serial Monitor.

## Main functions

| Function | What it does |
|---|---|
| `set_pulse_per_rotation(id, pulses)` | Pulses for one motor turn. Call before the motor is enabled |
| `homing_motor(id, speed, acc)` | Start homing to the origin sensor |
| `set_ready(id)` | Make the drive ready after homing |
| `set_speed(id, v)` / `set_acc(id, v)` / `set_decc(id, v)` | Profile speed, acceleration and deceleration |
| `set_homing_speed(id, v)` / `set_homing_acc(id, v)` | Homing speed and acceleration |
| `enable_position_mode(id)` / `enable_speed_mode(id)` | Choose the operating mode |
| `send_position(id, pos)` | Write an absolute target position |
| `start_motor(id)` / `stop_motor(id)` | Start the move, or stop |
| `read(frame)` | Read one received CAN frame (not on Teensy: use `can.onReceive(...)` there) |
| `license_valid()` / `deactivate()` | Check or reset the licence on this device |

## Drive parameter file

`parameter_file/delta_can.par` is a Delta ASDA-Soft parameter file with the drive settings these examples were tested with. Load it into the drive with ASDA-Soft, or use it as a reference for the CANopen settings.

## Safety

This library moves real motors. Test with the load disconnected and an emergency stop within reach.

## Licence

Free to download and evaluate. Use in a device or product requires a licence key from the author. See [LICENSE](LICENSE).

Not affiliated with or endorsed by Delta Electronics. "Delta" and "ASDA" are trademarks of their owner.
