# ugv_base_ros (PlatformIO)

Lower-computer firmware for the Waveshare UGV ROS driver (ESP32-WROOM-32). This is the Arduino sketch from `ugv_base_ros`, laid out for PlatformIO and Arduino-ESP32 4.0.0.

## Layout

- `src/main.cpp` — `setup()` / `loop()`. Boot is a short list of `*Init()` calls.
- `include/` — one translation unit, included only from `main.cpp`. The prefix is the kind of file:
  - `cfg_` board pins (`cfg_board.h`) and the JSON command catalog (`cfg_cmd.h`)
  - `dev_` a peripheral and its init: `dev_sense.h` (ICM-20948, INA219), `dev_drive.h` (wheels), `dev_arm.h` (RoArm-M2, SO-101, gimbal), `dev_ui.h` (OLED, headlights)
  - `net_` Wi-Fi, HTTP, and ESP-NOW (`net_link.h`) plus the page it serves (`net_page.h`)
  - `fs_store.h` LittleFS and NVS
  - `app_mission.h` mission files, then `app_dispatch.h` the JSON command switch (included last)
- `lib/SCServo/` — Feetech bus-servo library shipped with the original sketch
- `docs/` — power-module schematic, [serial link and ROS 2](docs/README.md), and the [command catalog](docs/serial-commands.md)

## Build

Install the [pioarduino IDE](https://marketplace.visualstudio.com/items?itemName=pioarduino.pioarduino-ide) extension (PlatformIO Core 6.2 or newer), then open this folder and build the `esp32dev` environment.

On Windows, Arduino-ESP32 4.0.0's prebuilt libraries contain paths longer than 260 characters. `platformio.ini` sets `core_dir` to `D:/pio` so the unpack does not go through the user-profile path. That directory already holds the extracted core.

```
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

The board target is `esp32dev` (4 MB flash, USB serial at 115200). The partition table is `huge_app` (3 MB application, 1 MB LittleFS). `-DICM_20948_USE_DMP` in `platformio.ini` turns on the SparkFun ICM-20948 DMP; do not edit `ICM_20948_C.h`.

Robot type is still selected at runtime, for example `{"T":900,"main":2,"module":2}`. How a host reaches the firmware over serial, and how a ROS 2 node uses that link, is in [docs/README.md](docs/README.md). Drive-motor and servo commands are in [docs/serial-commands.md](docs/serial-commands.md).
