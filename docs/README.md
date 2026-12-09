# From the Pi stack down to the wheels

This firmware is the lower computer. It has no ROS 2 client. The upper computer in this workspace is [`ugv_rpi`](https://github.com/waveshareteam/ugv_rpi): `app.py` opens the driver UART, and every control path on the Pi ends in one JSON line on that port. The command catalog is [serial-commands.md](serial-commands.md). This page is the path those lines travel, and the lines `ugv_rpi` actually writes.

`T:13` is the ROS-shaped command. `X` is `linear.x` in m/s, `Z` is `angular.z` in rad/s. The browser gamepad and the OpenCV line follower both send it. A ROS 2 node that publishes `cmd_vel` has to write that same line, and it has to be the only process on the port. While `app.py` is running, it already is.

## The port

| Port | Firmware | Rate | What it is |
|---|---|---|---|
| Host | `Serial` (UART0) | 115200 8N1 | USB on the driver board, and the GPIO UART wired to the Pi |
| Servo bus | `Serial1` | 1 000 000 8N1 | GPIO 18 RX, GPIO 19 TX. Feetech STS servos only |

JSON stays on the host port. `{"T":509,"cmd":1}` is the exception: it turns the host port into a raw byte bridge at 1 Mbps so a host can talk to the Feetech bus directly. Leave it with `{"T":509,"cmd":0}` sent at 1 Mbps before sending JSON again. `boardInit()` opens the host port at 115200.

`ugv_rpi/setup.sh` is what makes the Pi side of this wire a free UART. It removes the serial console from `cmdline.txt`, sets `dtparam=uart0=on`, adds `dtoverlay=disable-bt`, and disables `hciuart` and `bluetooth`. After that, `app.py` opens the port:

```python
if is_raspberry_pi5():
    base = BaseController('/dev/ttyAMA0', 115200)
else:
    base = BaseController('/dev/serial0', 115200)
```

`BaseController` (`ugv_rpi/base_ctrl.py`) is the only serial client. Writes go through a queue and a daemon thread, each as `json.dumps(data) + '\n'`. Reads use `ReadLine`, which splits on `\n`. One process can own the port. The Flask app and a monitor, a notebook, or a ROS 2 node cannot all open it.

`ReadLine` also probes `/dev/ttyUSB*` at 115200 and `/dev/ttyACM*` at 230400. Those are the optional extra sensor and the lidar (`base_config.extra_sensor`, `base_config.use_lidar`). Both default to off in `config.yaml`. They are separate devices. They are not this firmware.

## What the Pi sends at boot

`autorun.sh` starts `app.py` from the user crontab. Importing `app.py` opens the UART, starts a 15 second headlight pulse (`T:132`), and writes the robot name to the OLED (`T:3`). `cmd_on_boot()` then sends this list, in order, through `base.base_json_ctrl`:

| Line | Why |
|---|---|
| `{"T":142,"cmd":50}` | Minimum gap between `T:1001` lines, in milliseconds. The firmware default is already 50. |
| `{"T":131,"cmd":1}` | Turn the `T:1001` stream on. It already starts on. |
| `{"T":143,"cmd":0}` | Command echo off, so the Pi does not read its own writes back as if they were telemetry. |
| `{"T":4,"cmd":<module_type>}` | Select the module for this boot. `config.yaml` ships with `module_type: 0`. |
| `{"T":300,"mode":0,"mac":"EF:EF:EF:EF:EF:EF"}` | Ignore ESP-NOW broadcast drive commands. The base can still receive broadcast messages. |
| `{"T":303,"mac":"FF:FF:FF:FF:FF:FF"}` | Register the broadcast MAC as an ESP-NOW peer (`send -a -b`). |
| `{"T":900,"main":<main_type>,"module":<module_type>}` | Apply and save the robot. `main_type: 2` is UGV Rover, which sets wheel diameter 0.080 m and track 0.172 m. |

With `module_type` 1 the app then sends `T:144` (RoArm UI pose from `args_config`). With any other module, including 0, it sends `{"T":133,"X":0,"Y":0,"SPD":200,"ACC":10}` to centre the pan-tilt.

The four OLED lines the robot shows (`E:…`, `W:…`, `F/J:5000/8888`, uptime and RSSI) are `T:3` from `update_data_loop`, rewritten every 5 seconds. They are Pi status, painted by the firmware.

## Down: browser and vision to a wheel setpoint

Two sockets on port 5000.

`/json` (`templates/control.js` → `handle_socket_json` in `app.py`) receives a JSON object and passes it straight to `base_json_ctrl`. That is the path for driving, the gimbal, and the arm. `/ctrl` carries UI actions (camera mode, lights, record) that `app.py` turns into the same calls.

| What you do | Line on the UART |
|---|---|
| On-screen keys (W/A/S/D and the pad) | `{"T":1,"L":…,"R":…}` |
| Page heartbeat, every 2 s, while no gamepad is connected and line-follow is off | the same `T:1` pair again |
| Gamepad sticks | `{"T":13,"X":…,"Z":…}`, only when an axis value changes |
| Line following in `cv_ctrl.py` | `{"T":13,"X":…,"Z":…}` each processed frame, unless motion lock is on |
| Timelapse crawl | `{"T":1,"L":…,"R":…}` then `{"T":1,"L":0,"R":0}` |
| Gimbal drag, gamepad bumpers | `{"T":133,"X":…,"Y":…,"SPD":…,"ACC":…}` |
| Steady on / off | `{"T":137,"s":1,"y":…}` / `{"T":137,"s":0,"y":…}` |
| RoArm sliders | `{"T":144,"E":…,"Z":…,"R":…}` |
| Gripper buttons | `{"T":106,"cmd":3.14,…}` grab, `{"T":106,"cmd":1.57,…}` open |
| Headlights | `{"T":132,"IO4":…,"IO5":…}` |
| Page command line `base -c {…}` | whatever object you typed |
| Page command line `s 22` | writes `config.yaml`, then `{"T":900,"main":2,"module":2}` |

Keyboard speeds are scaled in the browser before they are emitted. `config.yaml` `max_speed` for UGV Rover is 1.3 m/s, and `control.js` starts `speed_rate` at 0.3, so a full forward key is 0.39 m/s until you pick the mid (0.66) or max (1.0) step. The 2 second repeat stores the pre-scale pair and sends the scaled pair again, which refreshes the firmware watchdog (3 seconds, `T:1` and `T:11` only).

`T:13` does not refresh that watchdog. The page stops the `T:1` repeat when a gamepad connects, and again while line-follow is the active CV mode, so a stream of `T:13` is not overwritten by the last key speeds. A stick held still sends nothing. Three seconds after the last `T:1`, `heartBeatCtrl()` sets both wheel speeds to 0 once. The next `T:13` applies again. A host that only streams `T:13` and then dies leaves the last setpoint in place until that one-shot zero, or until something sends `T:1`, `T:11`, or `T:0`.

`loop()` in `src/main.cpp` reads sensors, takes every complete line already in the UART, runs the motors, then writes telemetry:

```
sensePoll()           IMU FIFO -> ax..mz
serialCtrl()          host bytes until '\n' -> jsonCmdReceiveHandler()
server.handleClient() Wi-Fi HTTP, same command switch
armPoll()             servo bus
drivePoll()           encoders, PID, PWM
baseInfoFeedback()    one T:1001 line, if the stream is on
heartBeatCtrl()       wheel watchdog
```

`serialCtrl()` appends bytes until `\n`, parses them into `jsonCmdReceive` (768 bytes), and runs the command switch immediately. A line that is not JSON is dropped. `\n` is required. Several lines already sitting in the buffer are handled before the motors run again.

`rosCtrl()` turns `T:13` into the same closed-loop setpoint as `T:1`:

```
left  = X - Z * track / 2
right = X + Z * track / 2
```

| `main` | Robot | Wheel diameter | Track | Encoder counts per turn |
|---|---|---|---|---|
| 1 | RaspRover | 0.080 m | 0.125 m | 2100 |
| 2 | UGV Rover (boot default here) | 0.080 m | 0.172 m | 660 |
| 3 | UGV Beast | 0.0523 m | 0.141 m | 1092 |

`setGoalSpeed` ignores the command when either wheel would be outside −2 to 2 m/s, and both setpoints stay where they were. `spd_rate_A` and `spd_rate_B` (default 1, `T:138`) scale the setpoints after that check. `T:11` is open-loop PWM, −255 to 255, and it leaves the PID off until the next `T:1` or `T:13`.

Wi-Fi HTTP (`/js?json=…` on the ESP32's own AP) and ESP-NOW call the same switch. The Pi boot command `T:300` with mode 0 stops broadcast ESP-NOW from driving this base, so a second robot's broadcast is not a second joystick on top of the UART.

## Up: chassis telemetry

`baseFeedbackFlow` starts on. `baseInfoFeedback()` prints one line about every 50 ms (`feedbackFlowExtraDelay`). The Pi's boot command sets that gap to 50 again.

```json
{"T":1001,"L":0.0,"R":0.0,"ax":92,"ay":-440,"az":8306,"gx":2,"gy":-7,"gz":12,"mx":-622,"my":457,"mz":2498,"odl":0,"odr":2,"v":1197}
```

| Field | Meaning |
|---|---|
| `L`, `R` | Measured left and right wheel speed, m/s. Positive is forward. |
| `ax`, `ay`, `az` | Accelerometer, raw ICM-20948 DMP counts |
| `gx`, `gy`, `gz` | Gyro, raw DMP counts |
| `mx`, `my`, `mz` | Magnetometer, raw counts |
| `odl`, `odr` | Left and right wheel distance, centimetres, signed |
| `v` | Battery voltage in centivolts. `1197` is 11.97 V |

The IMU fields are counts. This firmware does not scale them to m/s² or rad/s. With a RoArm-M2 selected (`module` 1), `ax`, `ay`, and `az` in this packet are the arm pose in millimetres, and `ab`, `as`, `ae`, `at` plus `torB`, `torS`, `torE`, `torH` are added. With pan-tilt selected (`module` 2) the IMU fields stay, and `pan` and `tilt` are added in degrees.

`base_data_loop` in `app.py` calls `feedback_data()` about every 25 ms. That call keeps the latest JSON object in `base.base_data`. The page's battery readout is `base_data['v']`, forwarded on the `/ctrl` socket as feedback key `112` (`fb.base_voltage` in `config.yaml`). A `T:1003` line (ESP-NOW receive) is printed and handed to the camera overlay. Other `T` values sit in `base_data` until the next line replaces them. The page does not integrate `odl` / `odr` into a pose.

Replies to other commands (`T:504`, `T:505`, and the rest) are lines on this same port, between the `T:1001` lines. Read in a loop and dispatch on `T`.

## A ROS 2 node on this port

Publish and subscribe on the host. The serial port is the interface. Stop `app.py` first (`autorun.sh` will start it again on the next reboot), then open `/dev/ttyAMA0` on a Pi 5 or `/dev/serial0` on an older Pi, 115200 8N1.

| ROS 2 | On the wire |
|---|---|
| `geometry_msgs/Twist` in, conventionally `cmd_vel` | `{"T":13,"X":linear.x,"Z":angular.z}` and a `\n`. `linear.y`, `linear.z`, `angular.x`, and `angular.y` have no field here. |
| Keep the wheels alive | `T:13` does not refresh the 3 second watchdog. Also send `{"T":1,"L":0,"R":0}` on a `cmd_vel` timeout, or interleave a `T:1` of the same wheel speeds, or the firmware zeros the setpoint once and a dead publisher leaves it there. |
| `nav_msgs/Odometry` out | Integrate `odl` and `odr`. Per sample, `ds = (dl + dr) / 2` and `dθ = (dr - dl) / track`, with `dl` and `dr` in metres (`odl / 100`). `L` and `R` are the measured wheel speeds for the twist. Track comes from `main` in the table above. |
| `sensor_msgs/Imu` out | Scale `gx`…`az` in the node. The counts are raw DMP units. |
| Battery | `v / 100` volts. `T:1001` is already streaming at boot. |
| Arm, pan-tilt | `T:504` scan, `T:505` read, `T:506` one servo, `T:507` the six SO-101 joints, `T:133` pan-tilt degrees. See [serial-commands.md](serial-commands.md). |

`T` is a number. The line has to end with `\n`. The same read loop the Pi uses is enough:

```python
import json
import serial

port = serial.Serial("/dev/ttyAMA0", 115200, timeout=0.05)

def on_cmd_vel(msg):
    line = {"T": 13, "X": msg.linear.x, "Z": msg.angular.z}
    port.write((json.dumps(line) + "\n").encode())

def poll_base():
    raw = port.readline()
    if not raw:
        return None
    try:
        msg = json.loads(raw.decode())
    except (UnicodeDecodeError, json.JSONDecodeError):
        return None
    if msg.get("T") != 1001:
        return None
    return msg
```

Run the read on a timer or a thread. `T:1001` arrives whether or not a command was sent, and other `T` values arrive on the same stream. On shutdown, write `{"T":0}` and then close the port.

USB on a PC is the same protocol. `pio device monitor` is 115200. Stop the telemetry stream with `{"T":131,"cmd":0}` before typing, or the replies scroll away.
