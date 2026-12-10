# ugv_rover_esp_firmware

ESP32-WROOM-32 firmware for the Waveshare UGV driver board. The board closes the wheel loop, runs the Feetech servo bus, and reads the IMU and the battery. It has no ROS 2 client.

A host integrates by owning UART0 and exchanging one JSON object per line at 115200 8N1. On the robot that host is the `ugv_rover_ros2_bridge` node. The serial session is described in [docs/ros2-integration.md](docs/ros2-integration.md). The command tables are [docs/commands.md](docs/commands.md). Keyboard driving and the SO-101 teacher arm are `ugv_rover_teleop`.

The camera picture is not a UART message. Pan and tilt are: `T:133` down, and `pan` and `tilt` on `T:1001` when `module` is 2. The JPEG is a second container in `ugv_rover_ros2_bridge`, reading the V4L2 device on the Pi and publishing `/camera/image_raw/compressed`.

## Build and flash

Open this folder in PlatformIO (Core 6.2 or newer) and use the `esp32dev` environment. On this PC, `platformio.ini` sets `core_dir` to `D:/pio` so the Arduino-ESP32 4.0.0 core unpacks inside the 260-character path limit. That directory has to exist before the first build.

```
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

The monitor is already 115200. USB serial is the same protocol as the Pi GPIO UART. One process owns the port.

## Source

`src/main.cpp` is `setup()` and `loop()`. The headers in `include/` are one translation unit, included only from there:

| Prefix | Role |
|---|---|
| `cfg_` | Pins (`cfg_board.h`) and command ids (`cfg_cmd.h`) |
| `dev_` | IMU and battery, wheels, servos, OLED |
| `net_` | Wi-Fi, HTTP, ESP-NOW |
| `fs_` | LittleFS and NVS |
| `app_` | Boot mission, then the JSON command switch |

`lib/SCServo/` is the Feetech bus library. The servo bus is `Serial1` at 1 Mbps (GPIO 18 RX, GPIO 19 TX). JSON stays on `Serial`.
