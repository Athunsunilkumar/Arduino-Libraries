# delta_asda

Control a **Delta ASDA-A2** servo drive from an **ESP32** over RS485 (Modbus ASCII): servo on/off, position moves, reading the current position, and homing to an origin sensor with a completion wait.

> **Precompiled library.** The implementation ships as a compiled archive (`src/esp32/libdelta_asda.a`); the source code is not included. Using it requires a licence key, see [LICENSE](LICENSE).

## Requirements

- ESP32 board with **Arduino-ESP32 core 2.0.9** (the archive was built with that toolchain)
- An RS485 transceiver between the ESP32 serial port and the drive's RS485 port
- Drive set to 115200 baud, Modbus ASCII (`DELTA_BAURDRATE`)

## Install

1. Download this repository (**Code → Download ZIP**, or `git clone https://github.com/athunsunilkumar/Arduino-Libraries`).
2. Copy the `delta_asda` folder into your `Documents\Arduino\libraries` folder.
3. Restart the Arduino IDE. The example is under **File → Examples → delta_asda → sample_code**.

Keep only one `delta_asda` library installed, otherwise the two will clash.

## Quick example

```cpp
#include <delta_asda.h>
#define DELTA_SERIAL Serial2

delta_asda asda;

void setup() {
  Serial.begin(115200);
  DELTA_SERIAL.begin(DELTA_BAURDRATE);
  DELTA_SERIAL.setTimeout(5);
  asda.begin(&DELTA_SERIAL, "MOTOR001");   // serial port + device ID used for licensing
  asda.servo_on(0x01);
  asda.set_homing_mode_for_sensor(0x01);  // home drive 1 to its ORGP sensor
}

void loop() {
  asda.write_pos(0x01, 5000, 1500);        // position, speed
  asda.start_servo(0x01);
  while (asda.read_current_position(0x01) < 5000) { delay(1); }
}
```

## Main functions

| Function | What it does |
|---|---|
| `begin(stream, deviceId, licenseIO)` | Start the library on a serial port. Licence prompts use `licenseIO` (default `Serial`) |
| `servo_on(id)` / `servo_off(id)` | Enable or disable the drive |
| `write_pos(id, position, speed)` | Set the target position and speed |
| `start_servo(id)` | Move to the written position |
| `stop_motor(id)` | Stop the motor |
| `read_current_position(id)` | Read the current position |
| `set_homing_mode_for_sensor(id, timeout)` | Home to the origin sensor and wait. Returns `ASDA_HOMING_OK`, `_TIMEOUT`, `_ALARM`, `_COMM_ERROR` or `_NO_LICENSE` |
| `wait_homing_complete(id, timeout)` / `is_homing_completed(id)` | Check homing |
| `set_home_pos(id, pos)` / `set_position_as(id)` / `set_homing_speed(id, speed)` | Homing setup |
| `read_register_16(id, address, value)` | Read any 16-bit drive register |

## Safety

This library moves real motors. Test with the load disconnected and an emergency stop within reach.

## Licence

Free to download and evaluate. Use in a device or product requires a licence key from the author. See [LICENSE](LICENSE).

Not affiliated with or endorsed by Delta Electronics. "Delta" and "ASDA" are trademarks of their owner.
