# ugv_rover_ros_platformio

Lower-computer firmware for the Waveshare UGV ROS driver (ESP32-WROOM-32). It is the `ugv_base_ros` sketch, laid out for PlatformIO and Arduino-ESP32 4.0.0.

The upper computer is the Raspberry Pi program in [`ugv_rpi`](https://github.com/waveshareteam/ugv_rpi). In this workspace that tree sits beside this repo. The Pi owns the driver UART and sends one JSON object per line. This firmware closes the wheel loop, runs the servo bus, reads the IMU and the battery, and answers with JSON lines on the same port.

`ugv_rpi` is a Flask and OpenCV application (`app.py`), and that process is the host this board talks to. The line the firmware calls ROS control is `{"T":13,"X":0.1,"Z":0.3}`: forward speed in m/s and yaw rate in rad/s, the same two fields as `geometry_msgs/Twist` on `cmd_vel`. The on-screen keys use wheel speeds (`T:1`) instead. The path from the browser to the wheels is [docs/README.md](docs/README.md). The command list is [docs/serial-commands.md](docs/serial-commands.md).

## Layout

- `src/main.cpp` — `setup()` / `loop()`. Boot is a short list of `*Init()` calls.
- `include/` — one translation unit, included only from `main.cpp`. The prefix is the kind of file:
  - `cfg_` board pins (`cfg_board.h`) and the JSON command catalog (`cfg_cmd.h`)
  - `dev_` a peripheral and its init: `dev_sense.h` (ICM-20948, INA219), `dev_drive.h` (wheels), `dev_arm.h` (RoArm-M2, SO-101, gimbal), `dev_ui.h` (OLED, headlights)
  - `net_` Wi-Fi, HTTP, and ESP-NOW (`net_link.h`) plus the page it serves (`net_page.h`)
  - `fs_store.h` LittleFS and NVS
  - `app_mission.h` mission files, then `app_dispatch.h` the JSON command switch (included last)
- `lib/SCServo/` — Feetech bus-servo library shipped with the original sketch
- `docs/` — [the Pi UART link](docs/README.md) and the [command catalog](docs/serial-commands.md)

## Getting started

You need this repo, the [pioarduino IDE](https://marketplace.visualstudio.com/items?itemName=pioarduino.pioarduino-ide) extension (PlatformIO Core 6.2 or newer), and the driver board on USB. The Pi steps use the `ugv_rpi` tree.

### 1. Build and flash

Open this folder and build the `esp32dev` environment.

On Windows, Arduino-ESP32 4.0.0's prebuilt libraries contain paths longer than 260 characters. `platformio.ini` sets `core_dir` to `D:/pio` so the unpack stays out of the user-profile path. That directory has to exist and already hold the extracted core, or the build fails on the path length.

```
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor
```

The board target is `esp32dev` (4 MB flash, USB serial at 115200). The partition table is `huge_app` (3 MB application, 1 MB LittleFS). `-DICM_20948_USE_DMP` in `platformio.ini` turns on the SparkFun ICM-20948 DMP. Leave `ICM_20948_C.h` alone.

Upload uses the board's USB serial adapter. On the robot that adapter shares UART0 with the Pi, so stop `app.py` before `pio device monitor` or an upload that needs the port.

### 2. Check the link on USB

`boardInit()` opens the host port at 115200 8N1. Every command is one JSON object and a newline. The monitor speed is already 115200. In the Arduino IDE Serial Monitor, set the line ending to Newline.

Boot text is plain ASCII (`InfoPrint` defaults to 1). Keep lines that are a JSON object with a `T` field and ignore the rest. With the feedback stream on (the default), a `T:1001` line arrives about every 50 ms. Stop it, then roll the wheels and stop:

```json
{"T":131,"cmd":0}
{"T":1,"L":0.2,"R":0.2}
{"T":1,"L":0,"R":0}
```

`{"T":131,"cmd":1}` turns the stream back on. `{"T":0}` is the stop: both wheels to 0, torque off on every servo on the bus.

`T:1` and `T:11` refresh a 3 second watchdog. If neither arrives in that window, both drive motors are set to zero once. `T:13` applies the twist and does not refresh that window. Send `{"T":0}` or `{"T":1,"L":0,"R":0}` before you close the port.

### 3. Hand the port to the Pi

On the robot, ESP32 UART0 is wired to the Pi GPIO UART (GPIO 14 TX / GPIO 15 RX on the Pi). `ugv_rpi/setup.sh` prepares that UART:

- strips `console=ttyAMA0,…` and `console=serial0,…` from the kernel cmdline, so a login shell is not sitting on the driver port
- sets `dtparam=uart0=on` in `config.txt`
- appends `dtoverlay=disable-bt` and disables `hciuart.service` and `bluetooth.service`, so the PL011 UART is the one on the GPIO header

`ugv_rpi/app.py` is the process that opens the port, at 115200:

| Pi | Device node |
|---|---|
| Raspberry Pi 5 (`Raspberry Pi 5` in `/proc/cpuinfo`) | `/dev/ttyAMA0` |
| any other model | `/dev/serial0` |

`ugv_rpi/autorun.sh` installs a user crontab entry that starts `app.py` at boot (`~/ugv_rpi/ugv-env/bin/python ~/ugv_rpi/app.py`) and a second entry for Jupyter on port 8888. After `sudo ./setup.sh` and `./autorun.sh`, reboot. The OLED then shows the Ethernet address, the Wi-Fi address or the `AccessPopup` hotspot (`192.168.50.5`, password `1234567890`), `F/J:5000/8888`, and the Wi-Fi mode. The control page is `http://<pi-ip>:5000`.

`app.py` holds the port for as long as it runs. A second client (`pio device monitor`, a ROS 2 node, a notebook that constructs `BaseController`) fails to open it or splits the byte stream. Stop the Flask process before you take the UART from the PC.

Robot type is `ugv_rpi/config.yaml`, under `base_config`. The copy in the workspace is UGV Rover with no module:

```yaml
base_config:
  main_type: 2
  module_type: 0
  robot_name: UGV Rover
```

On startup the app writes that pair with `{"T":900,"main":2,"module":0}`, which selects the wheel diameter and track width and stores them across reboots. From the page's command line, `s 22` saves UGV Rover plus pan-tilt and sends the same `T:900`. The first digit is `main` (1 RaspRover, 2 UGV Rover, 3 UGV Beast). The second is `module` (0 none, 1 RoArm-M2, 2 pan-tilt).

### 4. Drive it from the page

Open `http://<pi-ip>:5000`.

- The on-screen keys emit `{"T":1,"L":…,"R":…}`. The page multiplies those speeds by `speed_rate` (0.3 until you pick a faster step) and repeats the last pair every 2 seconds, which is what keeps the 3 second watchdog fed.
- A gamepad emits `{"T":13,"X":…,"Z":…}` when a stick axis changes, and the page stops the `T:1` repeat while the pad is connected. `X` scales with `args_config.max_speed` (1.3 m/s on UGV Rover). `Z` scales with 3.14 rad/s.
- Line following (`cv_ctrl.py`) emits `T:13` the same way, and the page stops the `T:1` repeat while that mode is on, so the two commands do not fight.

The voltage shown on the page is `T:1001`'s `v` field, in centivolts (`1197` is 11.97 V). The read loop is `base_data_loop` in `app.py`, which calls `BaseController.feedback_data()` about every 25 ms.

What the Pi sends at boot, how a line becomes a wheel setpoint, and what a ROS 2 node has to do to take this port, is in [docs/README.md](docs/README.md).
