# Serial link, from the firmware up to ROS 2

This firmware is the lower computer. It does not speak ROS 2. A host (a Raspberry Pi, a Jetson, or a PC on the USB port) sends one JSON object per line, and the ESP32 answers with JSON lines on the same port. A ROS 2 node is that host: it owns the serial port and translates topics into those lines.

The command catalog is [serial-commands.md](serial-commands.md). This page is the path those commands travel.

## Two ports

| Port | Firmware | Rate | What it is |
|---|---|---|---|
| Host | `Serial` (UART0) | 115200 8N1 | USB on the driver board, and the GPIO UART wired to the Pi |
| Servo bus | `Serial1` | 1 000 000 8N1 | GPIO 18 RX, GPIO 19 TX. Feetech STS servos only |

JSON never goes out on the servo bus. `{"T":509,"cmd":1}` is the exception: it turns the host port into a raw byte bridge at 1 Mbps. Leave it with `{"T":509,"cmd":0}` sent at 1 Mbps before sending JSON again. `boardInit()` opens the host port at 115200.

On the robot the upper computer in `ugv_rpi` opens this same host port: `/dev/ttyAMA0` on a Pi 5, `/dev/serial0` on an older Pi, both at 115200. One process can own the port. The Flask app and a ROS 2 node cannot both open it.

## What each loop does

`loop()` in `src/main.cpp` reads sensors, takes a line from the host, runs the motors, then writes telemetry.

```
sensePoll()          IMU FIFO -> ax..mz
serialCtrl()         host bytes until '\n' -> jsonCmdReceiveHandler()
server.handleClient()
armPoll()            servo bus
drivePoll()          encoders, PID, PWM
baseInfoFeedback()   one T:1001 line, if the stream is on
heartBeatCtrl()      wheel watchdog
```

`serialCtrl()` appends bytes until `\n`, parses them into `jsonCmdReceive` (768 bytes), and runs the command switch immediately. A line that is not JSON is dropped. `\n` is required. Several lines already sitting in the buffer are handled before the motors run again.

Wi-Fi HTTP and ESP-NOW use the same switch. A browser and a ROS node are writing the same wheel setpoints.

Boot text is plain ASCII (`InfoPrint` defaults to 1). A parser keeps only lines that are a JSON object with a `T` field and ignores the rest. Command echo is off (`{"T":143,"cmd":1}` turns it on). With echo off, the host does not read its own commands back.

## Up: chassis telemetry

`baseFeedbackFlow` starts on. `baseInfoFeedback()` prints one line about every 50 ms (`feedbackFlowExtraDelay`). `{"T":142,"cmd":20}` is the minimum gap in milliseconds. `{"T":131,"cmd":0}` stops the stream, `{"T":131,"cmd":1}` starts it, `{"T":130}` prints one sample.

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

The IMU fields are counts, not m/s² or rad/s. This firmware does not scale them. With a RoArm-M2 selected (`module` 1), `ax`, `ay`, and `az` in this packet are the arm pose in millimetres, not the accelerometer, and `ab`, `as`, `ae`, `at` plus `torB`, `torS`, `torE`, `torH` are added. With pan-tilt selected (`module` 2) the IMU fields stay, and `pan` and `tilt` are added in degrees.

Replies to other commands (`T:504`, `T:505`, and the rest) are lines on this same port, between the `T:1001` lines. Read in a loop and dispatch on `T`. Do not read one line and assume it is the answer to the last write.

## Down: motion

`{"T":13,"X":0.1,"Z":0.3}` is the body twist. `X` is forward speed in m/s, `Z` is yaw rate in rad/s, positive yaw to the left. The firmware turns that into wheel speeds with the track width of the selected robot and then calls the same closed-loop setpoint as `T:1`:

```
left  = X - Z * track / 2
right = X + Z * track / 2
```

| `main` (`{"T":900,...}`) | Robot | Wheel diameter | Track |
|---|---|---|---|
| 1 | RaspRover | 0.080 m | 0.125 m |
| 2 | UGV Rover (boot default) | 0.080 m | 0.172 m |
| 3 | UGV Beast | 0.0523 m | 0.141 m |

`setGoalSpeed` ignores the command when either wheel would be outside −2 to 2 m/s, and both setpoints stay where they were. `spd_rate_A` and `spd_rate_B` (default 1, `T:138`) scale the setpoints after that check.

`T:1` is the same setpoint as left and right wheel speeds in m/s. `T:11` is open-loop PWM, −255 to 255, and it leaves the PID off until the next `T:1` or `T:13`. `{"T":0}` sets both wheels to 0 and drops torque on every servo on the bus.

### Watchdog

`T:1` and `T:11` store the time and clear the stop latch. `T:13` does neither.

`heartBeatCtrl()` runs every loop. If 3000 ms pass with no `T:1` and no `T:11`, it sets both wheel speeds to 0 once and latches. Further `T:13` lines still apply. The latch stays set, so that stop does not happen again until another `T:1` or `T:11`. `{"T":136,"cmd":3000}` changes the window, in milliseconds.

A node that only streams `T:13` and then dies leaves the last wheel setpoint in place. On shutdown, on a `cmd_vel` timeout, and before giving up the port, send `{"T":0}` or `{"T":1,"L":0,"R":0}`.

## ROS 2

Publish and subscribe on the host. The serial port is the only interface this firmware has for that.

| ROS 2 | On the wire |
|---|---|
| `geometry_msgs/Twist` in, conventionally `cmd_vel` | `{"T":13,"X":linear.x,"Z":angular.z}` and a `\n`. Ignore `linear.y`, `linear.z`, `angular.x`, `angular.y`. |
| `nav_msgs/Odometry` out | Integrate `odl` and `odr`. Per sample, `ds = (dl + dr) / 2` and `dθ = (dr - dl) / track`, with `dl` and `dr` in metres (`odl / 100`). `L` and `R` are the wheel speeds for the twist. |
| `sensor_msgs/Imu` out | `gx`…`az` only after the node applies a scale. Publishing the raw counts as SI units is wrong. |
| Battery | `v / 100` volts. |
| Arm, pan-tilt | `T:504` scan, `T:505` read, `T:506` one servo, `T:507` the six SO-101 joints, `T:133` pan-tilt degrees. See [serial-commands.md](serial-commands.md). |

`T` is a number. The line has to end with `\n`. A minimal subscriber:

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

Run the read on a timer or a thread. `T:1001` arrives whether or not a command was sent, and other `T` values arrive on the same stream. Give up the port in the node's shutdown: `{"T":0}` first, then close.

USB on a PC is the same protocol. `pio device monitor` is 115200. Stop the telemetry stream with `{"T":131,"cmd":0}` before typing, or the replies scroll away.
