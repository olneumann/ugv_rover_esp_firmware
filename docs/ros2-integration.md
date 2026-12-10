# ROS 2 integration over the ESP serial port

The ESP32 is the lower computer. A ROS 2 node on the host is the upper computer. The node opens UART0, writes command lines, and reads telemetry lines on the same port. Nothing on the board subscribes to a ROS graph.

Command tables: [commands.md](commands.md).

## Port

| | |
|---|---|
| Link | USB serial on the bench, or the driver-board UART wired to the Pi GPIO header |
| Device | Pi 5: `/dev/ttyAMA0`. Other Pi models: `/dev/serial0`. A PC uses the USB serial device |
| Framing | 115200 8N1, one JSON object, terminated by `\n` |
| Incoming size | 768 bytes. A line that is not JSON is dropped |
| Owner | One process. A second open splits the byte stream |

On the robot, stop any process that already holds the port (the Waveshare `app.py` service does, and its boot script starts it again after a reboot) before the node opens the device.

Boot text is plain ASCII while `InfoPrint` is 1, which is the default. Keep objects that contain `T` and ignore the other lines. With the stream on, a `T:1001` line arrives about every 50 ms whether or not the node sent a command.

## What moves across the wire

```mermaid
flowchart LR
  subgraph host [ROS 2 host]
    twist[cmd_vel Twist]
    joints[arm and pan-tilt goals]
    odom[Odometry]
    imu[Imu]
    bat[BatteryState]
    js[JointState]
  end

  subgraph uart [UART0 115200 8N1]
    down[JSON line to the ESP]
    up[JSON line from the ESP]
  end

  subgraph esp [ESP32]
    sw[command switch]
    pid[wheel speed PID]
    enc[wheel encoders]
    icm[ICM-20948]
    ina[INA219]
    sts[Feetech STS bus 1 Mbps]
  end

  twist -->|"T:13 X m/s, Z rad/s"| down
  joints -->|"T:133, T:506, T:507"| down
  down --> sw
  sw --> pid
  sw --> sts
  enc -->|"L, R, odl, odr"| up
  icm -->|"ax..az, gx..gz, mx..mz"| up
  ina -->|"v centivolts"| up
  sts -->|"T:505 pos, deg, load"| up
  up --> odom
  up --> imu
  up --> bat
  up --> js
```

`loop()` reads the IMU, drains every complete line already in the UART, runs the servo poll and the wheel PID, then writes one `T:1001` line when the stream is enabled. Several lines waiting in the buffer are applied before the motors run again, so the last drive line in that burst is the one that sticks.

Wi-Fi HTTP (`/js?json=…`) and ESP-NOW call the same switch. A second sender on those paths moves the same wheels. The bring-up line `{"T":300,"mode":0,"mac":"00:00:00:00:00:00"}` stops broadcast ESP-NOW from driving this base, which leaves the UART as the drive input.

## ROS 2 messages

| ROS 2 | Direction | On the wire |
|---|---|---|
| `geometry_msgs/Twist` on `cmd_vel` | host → ESP | `{"T":13,"X":linear.x,"Z":angular.z}`. `linear.y`, `linear.z`, `angular.x`, and `angular.y` have no field |
| `nav_msgs/Odometry` | ESP → host | Integrate `odl` and `odr` from `T:1001`. Fill the twist from `L` and `R` |
| `sensor_msgs/Imu` | ESP → host | `gx` `gy` `gz` `ax` `ay` `az` in `T:1001`, raw ICM-20948 DMP counts. Scale them in the node. This firmware does not publish orientation |
| `sensor_msgs/BatteryState` | ESP → host | `voltage = v / 100`. `1197` is 11.97 V |
| `sensor_msgs/JointState` for the SO-101 | both | Down: `T:507` or `T:506`. Up: `T:505` |
| Pan and tilt | both | Down: `T:133`. Up: `pan` and `tilt` in degrees, added to `T:1001` when `module` is 2 |

The picture stays off this port. A frame does not fit in a 115200 baud JSON line, and `T:1001` has to keep its 50 ms pace. `ugv_rover_ros2_bridge` runs a second container on the Pi that opens the V4L2 camera and publishes `sensor_msgs/CompressedImage` on `/camera/image_raw/compressed`.

Positive `X` is forward, in m/s. Positive `Z` is yaw rate, in rad/s, counterclockwise when viewed from above: the left wheel slows and the right wheel speeds up.

```
left  = X - Z * track / 2
right = X + Z * track / 2
```

`T:13` then uses the same closed-loop setpoint as `T:1`. A result outside −2 to 2 m/s on either wheel is ignored, and both setpoints stay where they were. `T:138` scales the accepted setpoints. The factors default to 1 and are clamped to 0..1.

| `main` | Robot | Wheel diameter | Track | Encoder counts per turn |
|---|---|---|---|---|
| 1 | RaspRover | 0.080 m | 0.125 m | 2100 |
| 2 | UGV Rover, firmware default | 0.080 m | 0.172 m | 660 |
| 3 | UGV Beast | 0.0523 m | 0.141 m | 1092 |

Use the same `track` in the odometry node that `T:900` selected on the board. A mismatch shows up as a yaw error, because the ESP already applied that track when it turned `Z` into wheel speeds, and the host applies it again when it turns wheel travel into yaw.

## Odometry from `T:1001`

`odl` and `odr` are cumulative wheel travel in centimetres, signed, positive forward. The firmware quantizes them to whole centimetres. Take deltas between samples, convert to metres, and integrate a differential-drive pose:

```
dl  = (odl - odl_prev) / 100
dr  = (odr - odr_prev) / 100
ds  = (dl + dr) / 2
dth = (dr - dl) / track

x  += ds * cos(th + dth / 2)
y  += ds * sin(th + dth / 2)
th += dth
```

Twist in the child frame:

```
linear.x  = (L + R) / 2
angular.z = (R - L) / track
```

`L` and `R` are measured wheel speeds in m/s, positive forward. Stamp the message with the host clock when the line is read. The ESP does not send a timestamp.

## IMU and battery

`T:1001` carries the latest raw DMP sample: accelerometer `ax` `ay` `az`, gyro `gx` `gy` `gz`, magnetometer `mx` `my` `mz`. Counts stay counts. `T:126` replies with roll, pitch, yaw, and a quaternion, and this firmware's sensor poll does not write those fields, so they stay at zero. Build `sensor_msgs/Imu` from the raw counts after applying the ICM-20948 scale in the node, and leave orientation unknown.

When `module` is 1 (RoArm-M2), `ax` `ay` `az` in `T:1001` are replaced by the arm pose in millimetres, and joint angles and torques are added. Keep `module` at 0 or 2 if those three fields are the accelerometer. With `module` 2, the IMU fields stay and `pan` and `tilt` are added in degrees.

## Drive watchdog

`T:1` and `T:11` refresh a 3 second watchdog (`T:136` changes the window, in milliseconds). `T:13` applies the twist and does not touch that timer. About 3 seconds after boot, or after the last `T:1` or `T:11`, the firmware sets both wheel speeds to zero once, including while a `T:13` stream is already running. The next `T:13` drives again. If the publisher then stops, that last twist stays in place, because the one-shot has already been used.

Stop the robot from the node:

| Event | Line |
|---|---|
| `cmd_vel` goes stale | `{"T":1,"L":0,"R":0}` |
| Node shutdown, wheels only | `{"T":1,"L":0,"R":0}` |
| Node shutdown, wheels and every servo | `{"T":0}` |

`T:0` zeros the wheels and releases torque on servo ID 254, which is every servo on the bus, including the arm and the camera. Use it as the e-stop. Use `T:1` zeros as the `cmd_vel` timeout so a stale twist does not drop the arm.

`T:11` is open-loop PWM from −255 to 255 and it leaves the speed PID off until the next `T:1` or `T:13`. A `cmd_vel` bridge should stay on `T:13`.

## Bring-up

Send these once after the port is open, each as its own line. The firmware already boots with UGV Rover, no module, the stream on, a 50 ms gap, and echo off. Sending them makes the ROS session independent of whatever the flash boot mission stored.

| Line | Why |
|---|---|
| `{"T":900,"main":2,"module":0}` | UGV Rover geometry. Use `"module":2` when the node also wants `pan` and `tilt` in `T:1001` |
| `{"T":131,"cmd":1}` | `T:1001` stream on |
| `{"T":142,"cmd":50}` | Minimum gap between `T:1001` lines, in milliseconds |
| `{"T":143,"cmd":0}` | Command echo off, so the node does not see its own writes as telemetry |
| `{"T":300,"mode":0,"mac":"00:00:00:00:00:00"}` | ESP-NOW broadcast does not drive this base |

`T:900` also appends that selection to the flash boot mission, so it survives reboot.

`{"T":32,"ip":"192.168.1.42","iface":"wlan0"}` is separate from bring-up. The host sends it when it knows its own IPv4, and the OLED alternates that address with the ESP Wi-Fi lines. Send it again after the ESP reboots. `{"T":32,"ip":""}` clears it.

Read on a timer or a thread. Dispatch on `T`. Replies to other commands (`T:504`, `T:505`, and the rest) arrive on this same stream, between the `T:1001` lines.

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
    return msg
```

`poll_base()` returns every JSON object. Keep `T:1001` for odometry, IMU, and battery, and dispatch the other `T` values to their subscribers. On shutdown, write the stop line from the table above, then close the port.

`{"T":509,"cmd":1}` is outside this session. It answers once and then turns the host port into a raw Feetech byte bridge at 1 Mbps. A JSON node that sends it loses the stream until something sends `{"T":509,"cmd":0}` at 1 Mbps, or the board resets.
