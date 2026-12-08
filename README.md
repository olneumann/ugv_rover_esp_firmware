# ugv_base_ros (PlatformIO)

Lower-computer firmware for the Waveshare UGV ROS driver (ESP32-WROOM-32). This is the Arduino sketch from `ugv_base_ros`, laid out for PlatformIO and Arduino-ESP32 4.0.0.

## Layout

- `src/main.ino` — `setup()` / `loop()`
- `include/` — firmware modules. They are still one translation unit (globals and function bodies live in the headers), included only from `main.ino`.
- `lib/SCServo/` — Feetech bus-servo library shipped with the original sketch
- `docs/` — power-module schematic and [serial commands](docs/serial-commands.md)

## Build

Install the [pioarduino IDE](https://marketplace.visualstudio.com/items?itemName=pioarduino.pioarduino-ide) extension (PlatformIO Core 6.2 or newer), then open this folder and build the `esp32dev` environment.

On Windows, Arduino-ESP32 4.0.0's prebuilt libraries contain paths longer than 260 characters. Enable long paths (`LongPathsEnabled`), or point PlatformIO at a short directory before the first build:

```
set PLATFORMIO_CORE_DIR=D:\pio
```

```
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

The board target is `esp32dev` (4 MB flash, USB serial at 115200). The partition table is `huge_app` (3 MB application, 1 MB LittleFS). `-DICM_20948_USE_DMP` in `platformio.ini` turns on the SparkFun ICM-20948 DMP; do not edit `ICM_20948_C.h`.

Robot type is still selected at runtime, for example `{"T":900,"main":2,"module":2}`. Drive-motor and servo commands are in [docs/serial-commands.md](docs/serial-commands.md).
