# Serial commands

The ESP32 accepts one JSON object per line on the host UART at **115200 8N1**. The line must end with `\n`. That UART is the USB serial adapter on the bench, and it is `/dev/ttyAMA0` (Pi 5) or `/dev/serial0` (any other Pi) when [`ugv_rpi`](https://github.com/waveshareteam/ugv_rpi) owns the port. How the Pi gets there is [README.md](README.md).

```
pio device monitor
```

`platformio.ini` already sets the monitor to 115200. In the Arduino IDE Serial Monitor, set the line ending to **Newline**. Stop `app.py` first. It is the owner of this UART on the robot.

While the base feedback stream is on (the default, and what `app.py` asks for again at boot), the port prints a `T:1001` line about every 50 ms: wheel speed, IMU, odometry in centimetres, and battery voltage in centivolts (`1197` is 11.97 V). Stop it before typing commands, or the replies scroll away:

```json
{"T":131,"cmd":0}
```

`{"T":131,"cmd":1}` turns the stream back on. `{"T":130}` prints one sample. `{"T":142,"cmd":50}` is the minimum gap in milliseconds. The Pi sends that at boot.

`T:1` and `T:11` refresh a 3 second watchdog. If neither arrives in that window, both drive motors are set to zero once. Change the window with `{"T":136,"cmd":3000}` (milliseconds). `T:13` does not refresh it. The web page repeats the last `T:1` every 2 seconds so keyboard driving stays inside the window. A gamepad and line-follow send only `T:13`, and the page suspends that repeat while they are active.

`{"T":0}` is the emergency stop. It sets both wheel speeds to 0 and releases torque on every servo on the bus (ID 254). `BaseController.gimbal_emergency_stop()` sends this line.

Command echo is off (`{"T":143,"cmd":0}`, also sent at boot). `{"T":143,"cmd":1}` turns it on. With echo off, the host does not read its own commands back.

## What ugv_rpi writes

`config.yaml` `cmd_config` is the command numbers the page looks up. The objects below are what `base_ctrl.py`, `app.py`, `cv_ctrl.py`, and `templates/control.js` put on the wire.

| Goal | Command | Where |
|---|---|---|
| Wheel speeds, m/s, closed loop | `{"T":1,"L":0.2,"R":0.2}` | On-screen keys, 2 s heartbeat, timelapse |
| Body twist, m/s and rad/s | `{"T":13,"X":0.1,"Z":0.3}` | Gamepad, line following |
| Open-loop PWM, −255 to 255 | `{"T":11,"L":80,"R":80}` | `cmd_config.cmd_pwm_ctrl`, available to `base -c` |
| Pan-tilt degrees | `{"T":133,"X":0,"Y":0,"SPD":0,"ACC":32}` | Gimbal drag and gamepad |
| Pan-tilt nudge | `{"T":141,"X":0,"Y":0,"SPD":300}` | `cmd_config.cmd_gimbal_base_ctrl` |
| Gimbal steady | `{"T":137,"s":1,"y":0}` | Steady button |
| Headlights, PWM 0–255 | `{"T":132,"IO4":255,"IO5":255}` | Light buttons, the 15 s boot pulse |
| OLED line | `{"T":3,"lineNum":0,"Text":"UGV Rover"}` | Boot screen, rewritten every 5 s |
| OLED default layout | `{"T":-3}` | `base_default_oled()` |
| RoArm pose from the page | `{"T":144,"E":60,"Z":24,"R":0}` | Arm sliders, and boot when `module_type` is 1 |
| Gripper, radians | `{"T":106,"cmd":3.14,"spd":0,"acc":0}` | Gripper buttons |
| Module for this boot | `{"T":4,"cmd":2}` | `cmd_on_boot`, from `module_type` |
| Save robot type | `{"T":900,"main":2,"module":2}` | Boot, and the `s 22` command |
| Release every servo | `{"T":210,"cmd":0}` | The page Release button. `id` is ignored; the firmware calls torque on ID 254 |
| Servo ID / centre | `{"T":501,"raw":1,"new":7}` / `{"T":502,"id":7}` | `bus_servo_id_set` / `bus_servo_mid_set` |
| Feedback on, echo off, 50 ms | `{"T":131,"cmd":1}` `{"T":143,"cmd":0}` `{"T":142,"cmd":50}` | `cmd_on_boot` |

`main` is 1 RaspRover, 2 UGV Rover, 3 UGV Beast. `module` is 0 none, 1 RoArm-M2, 2 pan-tilt. `s 22` on the page writes both into `config.yaml` and sends `T:900`.

The page's "set pan id" and "set tilt id" buttons still call `T:501` with new IDs **2** and **1** (`s_panid` / `s_tilid` in `app.py`). This firmware addresses camera tilt as **7** and camera pan as **8**, because 1–6 are the SO-101. Use the `T:501` lines in the pan-tilt section below, from the monitor, with the arm unplugged. The page buttons will collide with the arm.

## Drive motors

`L` is the left wheel, `R` is the right wheel. Positive is forward. Values outside −2 to 2 m/s are ignored, and both setpoints stay where they were.

| Goal | Command |
|---|---|
| Both wheels forward at 0.2 m/s | `{"T":1,"L":0.2,"R":0.2}` |
| Spin in place (left back, right forward) | `{"T":1,"L":-0.2,"R":0.2}` |
| Stop | `{"T":1,"L":0,"R":0}` |

`T:1` is closed-loop speed. `T:11` is open-loop PWM and it turns the speed PID off until the next `T:1` or `T:13`:

```json
{"T":11,"L":80,"R":80}
```

`T:13` is the twist the Pi gamepad and line follower send. The firmware turns it into wheel speeds with the track of the selected robot, then calls the same setpoint as `T:1`:

```
left  = X - Z * track / 2
right = X + Z * track / 2
```

```json
{"T":13,"X":0.1,"Z":0.3}
```

| `main` | Robot | Wheel diameter | Track |
|---|---|---|---|
| 1 | RaspRover | 0.080 m | 0.125 m |
| 2 | UGV Rover (boot default) | 0.080 m | 0.172 m |
| 3 | UGV Beast | 0.0523 m | 0.141 m |

`spd_rate_A` and `spd_rate_B` default to 1. `{"T":138,"L":1,"R":1}` scales the setpoints after the ±2 m/s check. `{"T":139}` reads them, `{"T":140}` saves them.

## Chassis stream

```json
{"T":1001,"L":0.0,"R":0.0,"ax":92,"ay":-440,"az":8306,"gx":2,"gy":-7,"gz":12,"mx":-622,"my":457,"mz":2498,"odl":0,"odr":2,"v":1197}
```

| Field | Meaning |
|---|---|
| `L`, `R` | Measured wheel speed, m/s |
| `ax`, `ay`, `az` | Accelerometer, raw ICM-20948 DMP counts |
| `gx`, `gy`, `gz` | Gyro, raw DMP counts |
| `mx`, `my`, `mz` | Magnetometer, raw counts |
| `odl`, `odr` | Wheel distance, centimetres, signed |
| `v` | Battery, centivolts |

The IMU fields are counts. With `module` 1, `ax`/`ay`/`az` in this packet are the RoArm pose in millimetres, and `ab`, `as`, `ae`, `at`, `torB`, `torS`, `torE`, `torH` are added. With `module` 2, `pan` and `tilt` are added in degrees. The Pi page shows `v` and leaves the rest in `base.base_data`.

## Servo bus

Pan-tilt and the SO-101 share one Feetech STS bus at 1 Mbps. Each servo needs its own ID.

| ID | Device |
|---|---|
| 1 | SO-101 shoulder_pan |
| 2 | SO-101 shoulder_lift |
| 3 | SO-101 elbow_flex |
| 4 | SO-101 wrist_flex |
| 5 | SO-101 wrist_roll |
| 6 | SO-101 gripper |
| 7 | Camera tilt |
| 8 | Camera pan |
| 11–15 | RoArm-M2, only if that arm is mounted |

Position ticks run from 0 to 4095 over one turn. 2048 ticks is 180°. `deg` in the commands below is that same servo frame (`ticks * 360 / 4096`), including whatever homing offset is already stored in the servo.

### See what is connected

```json
{"T":504}
```

Reply:

```json
{"T":504,"n":8,"id":[1,2,3,4,5,6,7,8],"so101":1}
```

`n` is how many IDs from 1 to 32 answered. `"so101":1` means 1 through 6 all answered. `{"T":504,"max":16}` stops the scan at that ID.

Read every servo from the last scan, or one ID:

```json
{"T":505}
{"T":505,"id":6}
```

A single-servo reply looks like:

```json
{"T":505,"id":6,"name":"gripper","ok":1,"pos":2048,"deg":180.0,"spd":0,"load":0,"v":12.0,"temp":36}
```

`v` is volts. `ok:0` means that ID did not answer.

### Move one servo

`spd` is steps per second, 0 to 3400. 0 is the servo's maximum. The default is 600. `acc` is 0 to 254, default 20.

```json
{"T":506,"id":6,"pos":2200,"spd":400,"acc":20}
{"T":506,"id":8,"deg":180}
```

ID 8 is the camera pan. ID 7 is the camera tilt. The same command moves an SO-101 joint when the ID is 1–6.

Move the six arm joints in ID order. A shorter array moves only the first joints:

```json
{"T":507,"deg":[180,180,180,180,180,90],"spd":400,"acc":20}
{"T":507,"pos":[2048,2048,2048,2048,2048,2048]}
```

### Torque

`T:508` is the per-joint torque command. `cmd` 1 holds, `cmd` 0 releases. With no `id`, this applies only to SO-101 IDs 1–6, so the camera servos stay powered:

```json
{"T":508,"cmd":0}
{"T":508,"id":6,"cmd":1}
```

`{"T":508,"id":254,"cmd":0}` releases every servo on the bus, including pan and tilt.

`T:210` is the command the Pi Release button sends (`cmd_config.cmd_servo_torque`). The handler ignores `id` and always calls torque on ID 254:

```json
{"T":210,"cmd":0}
```

`{"T":0}` does the same release, and it also zeros the wheels.

### Pan-tilt angles

These commands address IDs 7 and 8. Pan `X` is −180 to 180 degrees. Tilt `Y` is −30 to 90 degrees. They do not use the SO-101 `pos` field. The page and `BaseController.gimbal_ctrl` send `T:133`.

```json
{"T":133,"X":0,"Y":0,"SPD":0,"ACC":32}
{"T":134,"X":45,"Y":20,"SX":300,"SY":300}
{"T":135}
```

`T:135` drops torque on pan and tilt for a few milliseconds, then turns it back on, which stops a move.

`{"T":4,"cmd":2}` selects the pan-tilt module until the next reset and starts polling IDs 7 and 8. `{"T":4,"cmd":0}` selects no module. `{"T":900,"main":2,"module":2}` saves UGV Rover plus pan-tilt across reboots. That is the `s 22` command on the Pi page.

### Give the pan-tilt servos their IDs

A servo that still has its old ID will collide with the SO-101. Unplug the arm so only the camera servos are on the connector, then:

```json
{"T":501,"raw":1,"new":7}
{"T":501,"raw":2,"new":8}
```

The monitor prints `change: 1 succeed` or `change: 1 failed`. Plug the arm back in and send `{"T":504}` again. The list should be 1–8 with `"so101":1`.

`{"T":502,"id":7}` stores the current position as that servo's middle. That rewrites the servo's zero, so use it only when the joint is physically where you want centre.

## Robot type, feedback, and the Pi boot lines

```json
{"T":900,"main":2,"module":0}
{"T":4,"cmd":0}
{"T":131,"cmd":1}
{"T":142,"cmd":50}
{"T":143,"cmd":0}
{"T":300,"mode":0,"mac":"EF:EF:EF:EF:EF:EF"}
{"T":303,"mac":"FF:FF:FF:FF:FF:FF"}
```

`T:900` selects the chassis and the module and stores both. `T:4` selects the module until the next reset. `T:300` mode 0 is what `cmd_on_boot` sends so ESP-NOW broadcast commands do not drive this base. `T:303` registers the broadcast MAC as a peer, which is the page command `send -a -b`.

`{"T":605,"cmd":1}` is the boot default for debug text on the host port (0 off, 1 text, 2 feedback flow). `{"T":600}` reboots the ESP32.
