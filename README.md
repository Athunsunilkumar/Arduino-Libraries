# Arduino Libraries

Arduino libraries by [Athun Sunilkumar](https://github.com/athunsunilkumar), for motion control and industrial hardware.

| Library | Board | What it does |
|---|---|---|
| [**delta_asda**](delta_asda) | ESP32 | Control Delta ASDA-A2 servo drives over RS485 (Modbus ASCII): position moves, position read-back and homing |
| [**delta_asda_can**](delta_asda_can) | ESP32, Teensy 4.x | Control Delta ASDA servo drives over CANopen: homing, speed/acceleration profiles and absolute position moves |

## Install a library

1. Download this repository: **Code → Download ZIP**, or
   ```powershell
   git clone https://github.com/athunsunilkumar/Arduino-Libraries
   ```
2. Copy the library's folder (for example `delta_asda`) into `Documents\Arduino\libraries`.
3. Restart the Arduino IDE.

Each library has its own README and LICENSE in its folder. Check those for requirements and usage terms.
