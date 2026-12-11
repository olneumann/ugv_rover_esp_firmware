# Serial commands

Every command is one JSON object on UART0 at 115200 8N1, ended with `\n`. The ROS 2 session that should own that port is [ros2-integration.md](ros2-integration.md).

`T` is a number. A line that fails to parse is dropped. The incoming buffer is 768 bytes. Echo is off by default (`T:143`). Replies are further JSON lines on the same port, mixed with the `T:1001` stream.

While that stream is on, stop it before typing at a monitor, or the replies scroll away:

```json
{"T":131,"cmd":0}
```

## Safety

| T | Command | Effect |
|---|---|---|
| 0 | `{"T":0}` | Both wheel speeds to 0. Torque off on servo ID 254, every servo on the bus |
| 1 | `{"T":1,"L":0,"R":0}` | Closed-loop stop. Also refreshes the drive watchdog |
| 136 | `{"T":136,"cmd":3000}` | Watchdog window in milliseconds. Default 3000. Refreshed by `T:1` and `T:11` only |
| 999 | defined, no handler | Sending it does nothing |

`T:0` is the e-stop. A `cmd_vel` timeout should send `T:1` zeros so the arm and the camera keep torque. See the watchdog section in the integration doc.

## Drive

`L` is the left wheel, `R` is the right wheel. Positive is forward.

| T | Command | Effect |
|---|---|---|
| 1 | `{"T":1,"L":0.2,"R":0.2}` | Closed-loop wheel speed, m/s. Refreshes the watchdog and turns the PID on |
| 13 | `{"T":13,"X":0.1,"Z":0.3}` | Body twist. `X` m/s forward, `Z` rad/s yaw. Same setpoint as `T:1`. Does not refresh the watchdog |
| 11 | `{"T":11,"L":80,"R":80}` | Open-loop PWM, −255 to 255. Turns the speed PID off until the next `T:1` or `T:13`. Refreshes the watchdog |
| 2 | `{"T":2,"P":20,"I":2500,"D":0,"L":255}` | Speed PID gains and windup limit |
| 138 | `{"T":138,"L":1,"R":1}` | Scale applied after the ±2 m/s check. Each factor is clamped to 0..1. Default 1 |
| 139 | `{"T":139}` | Reply `{"T":139,"L":1,"R":1}` |
| 140 | `{"T":140}` | Append the current scales to the flash boot mission |

`T:13` converts twist to wheel speed with the track of the selected robot, then calls `T:1`'s setpoint:

```
left  = X - Z * track / 2
right = X + Z * track / 2
```

Either wheel outside −2 to 2 m/s rejects the whole command. Both PID setpoints stay where they were.

| `main` | Robot | Wheel diameter | Track | Counts per turn |
|---|---|---|---|---|
| 1 | RaspRover | 0.080 m | 0.125 m | 2100 |
| 2 | UGV Rover, firmware default | 0.080 m | 0.172 m | 660 |
| 3 | UGV Beast | 0.0523 m | 0.141 m | 1092 |

## Telemetry stream

| T | Command | Effect |
|---|---|---|
| 131 | `{"T":131,"cmd":1}` | Stream on. `cmd` 0 turns it off. Default on |
| 130 | `{"T":130}` | Print one `T:1001` sample now |
| 142 | `{"T":142,"cmd":50}` | Minimum gap between stream lines, milliseconds. Default 50 |
| 143 | `{"T":143,"cmd":0}` | Echo of accepted commands. 0 off (default), 1 on. Echo requires `InfoPrint` 1 |
| 605 | `{"T":605,"cmd":1}` | 0 silent, 1 debug text (default), 2 flow feedback |

### `T:1001` fields

```json
{"T":1001,"L":0.0,"R":0.0,"ax":92,"ay":-440,"az":8306,"gx":2,"gy":-7,"gz":12,"mx":-622,"my":457,"mz":2498,"odl":0,"odr":2,"v":1197}
```

| Field | Unit | Meaning |
|---|---|---|
| `L`, `R` | m/s | Measured left and right wheel speed. Positive is forward |
| `odl`, `odr` | cm | Cumulative wheel travel, signed, whole centimetres |
| `ax`, `ay`, `az` | raw counts | Accelerometer, ICM-20948 DMP |
| `gx`, `gy`, `gz` | raw counts | Gyro, ICM-20948 DMP |
| `mx`, `my`, `mz` | raw counts | Magnetometer |
| `v` | centivolts | Battery. `1197` is 11.97 V |

`module` changes the same packet:

| `module` | Extra or replaced fields |
|---|---|
| 0 | Packet as above |
| 1 | `ax` `ay` `az` become the RoArm pose in millimetres. Adds `ab` `as` `ae` `at` (joint radians) and `torB` `torS` `torE` `torH` |
| 2 | IMU fields stay. Adds `pan` and `tilt` in degrees |

## IMU

| T | Command | Reply |
|---|---|---|
| 126 | `{"T":126}` | `T:1002` with `r` `p` `y` and `q0`..`q3`. The sensor poll does not write these, so they stay 0 |
| 127 | `{"T":127}` | Read DMP biases, apply them, reply `T:129` with `gx` `gy` `gz` `ax` `ay` `az` `cx` `cy` `cz`. The base has to sit still. Takes several seconds |
| 128 | `{"T":128}` | Reply `T:129` with a compensation quaternion `qc0`..`qc3` computed from the current roll and pitch |
| 129 | `{"T":129,"gx":0,"gy":0,"gz":0,"ax":0,"ay":0,"az":0,"cx":0,"cy":0,"cz":0}` | Store those biases and reply `T:129` |

For `sensor_msgs/Imu`, scale the raw counts in `T:1001`. Leave orientation unset.

## Chassis and module

| T | Command | Effect |
|---|---|---|
| 900 | `{"T":900,"main":2,"module":0}` | Select chassis and module, and store both in the boot mission |
| 4 | `{"T":4,"cmd":0}` | Select the module until the next reset. 0 none, 1 RoArm-M2, 2 pan-tilt |
| 600 | `{"T":600}` | Reboot |

`main` is 1 RaspRover, 2 UGV Rover, 3 UGV Beast. `T:900` is the line that makes the odometry track match the board.

## Pan-tilt

Camera tilt is servo ID 7. Camera pan is servo ID 8. Pan `X` is clamped to −180..180 degrees. Tilt `Y` is clamped to −30..90 degrees.

| T | Command | Effect |
|---|---|---|
| 133 | `{"T":133,"X":0,"Y":0,"SPD":0,"ACC":32}` | Move pan and tilt together, and turn steady mode off. `SPD` and `ACC` are mapped from a 0..360 range onto servo units |
| 134 | `{"T":134,"X":45,"Y":20,"SX":300,"SY":300}` | Move with separate pan and tilt speeds, each clamped to 1..2500. Turns steady mode off |
| 135 | `{"T":135}` | Torque off on IDs 7 and 8 for a few milliseconds, then torque back on. Stops a move |
| 137 | `{"T":137,"s":1,"y":0}` | Steady mode. `s` 1 on, 0 off. `y` is the tilt bias, clamped to −45..90 |
| 141 | `{"T":141,"X":0,"Y":0,"SPD":300}` | Nudge. −1 decrease, 1 increase, 0 stop, 2 and 2 centre |

`T:4` with `cmd` 2 starts polling IDs 7 and 8, which is what puts `pan` and `tilt` into `T:1001`.

A servo that still has ID 1 or 2 will collide with the SO-101. Unplug the arm so only the camera servos are on the connector, then:

```json
{"T":501,"raw":1,"new":7}
{"T":501,"raw":2,"new":8}
```

The monitor prints `change: 1 succeed` or `change: 1 failed`. `{"T":502,"id":7}` stores the current position as that servo's middle and rewrites its zero.

## Servo bus

Pan-tilt and the SO-101 share one Feetech STS bus at 1 Mbps. Position ticks run from 0 to 4095 over one turn. 2048 ticks is 180°. `deg` is `ticks * 360 / 4096`, including the homing offset already stored in the servo.

| ID | Joint |
|---|---|
| 1 | `shoulder_pan` |
| 2 | `shoulder_lift` |
| 3 | `elbow_flex` |
| 4 | `wrist_flex` |
| 5 | `wrist_roll` |
| 6 | `gripper` |
| 7 | Camera tilt |
| 8 | Camera pan |
| 11 | RoArm base, only when that arm is mounted |
| 12 | RoArm shoulder, driving |
| 13 | RoArm shoulder, driven |
| 14 | RoArm elbow |
| 15 | RoArm gripper |

| T | Command | Effect |
|---|---|---|
| 504 | `{"T":504}` | Ping IDs 1..32. `{"T":504,"max":16}` stops the scan earlier |
| 505 | `{"T":505}` | Read every ID from the last scan. `{"T":505,"id":6}` reads one |
| 506 | `{"T":506,"id":6,"pos":2200,"spd":400,"acc":20}` | Move one servo. `pos` 0..4095, or `deg` instead of `pos` |
| 507 | `{"T":507,"deg":[180,180,180,180,180,90],"spd":400,"acc":20}` | Move SO-101 joints in ID order. A shorter array moves only the first joints. `pos` is the tick form |
| 508 | `{"T":508,"cmd":0}` | Torque. No `id`: IDs 1..6 only, so the camera stays powered. `cmd` 1 holds, 0 releases |
| 508 | `{"T":508,"id":254,"cmd":0}` | Torque on one ID. 254 is every servo on the bus |
| 501 | `{"T":501,"raw":1,"new":7}` | Change a servo ID |
| 502 | `{"T":502,"id":7}` | Store the current position as that servo's middle |
| 503 | `{"T":503,"id":14,"p":16}` | Servo P gain |
| 210 | `{"T":210,"cmd":0}` | Torque on ID 254. The handler ignores `id`. `cmd` 0 releases, 1 holds |
| 509 | `{"T":509,"cmd":1}` | Leave JSON. Host port becomes a raw byte bridge at 1 Mbps |

`spd` is steps per second, 0 to 3400. 0 is the servo's maximum. Default 600. `acc` is 0 to 254. Default 20.

Scan reply:

```json
{"T":504,"n":8,"id":[1,2,3,4,5,6,7,8],"so101":1}
```

`n` is how many IDs answered. `so101` is 1 when IDs 1 through 6 all answered.

Single-servo reply. `v` here is volts. `ok` 0 means that ID did not answer.

```json
{"T":505,"id":6,"name":"gripper","ok":1,"pos":2048,"deg":180.0,"spd":0,"load":0,"v":12.0,"temp":36}
```

`T:505` with no `id` scans first if it has never scanned, then one object per online servo, then a closing `{"T":505,"n":N,"so101":1}`.

`T:506` replies `{"T":506,"id":6,"ok":1,"pos":2200,"deg":193.4}`. `T:507` replies `{"T":507,"ok":1,"n":6}`. `T:508` replies `{"T":508,"cmd":0,"ok":1,...}`.

### Raw bridge

`{"T":509,"cmd":1}` at 115200 prints `{"T":509,"cmd":1,"baud":1000000}` and then forwards bytes between the host port and the servo bus. Reopen the host at 1 Mbps. Leave with `{"T":509,"cmd":0}` sent at 1 Mbps, read the ack, and reopen at 115200. A board reset also leaves the bridge. A ROS JSON node should stay at 115200.

A failed poll of pan or tilt can also print `{"T":1005,"id":8,"status":0}` when debug text is on.

## RoArm-M2

These apply when that arm is the mounted module (IDs 11..15). Angles in the radian commands are radians. `T:105` replies as `T:1051`.

| T | Command | Effect |
|---|---|---|
| 100 | `{"T":100}` | Move to the init pose |
| 101 | `{"T":101,"joint":1,"rad":0,"spd":0,"acc":10}` | One joint, radians. Joint 1 base, 2 shoulder, 3 elbow, 4 hand |
| 102 | `{"T":102,"base":0,"shoulder":0,"elbow":1.57,"hand":1.57,"spd":0,"acc":10}` | All four joints, radians |
| 103 | `{"T":103,"axis":2,"pos":0,"spd":0.25}` | One Cartesian axis. 1 x, 2 y, 3 z, 4 t |
| 104 | `{"T":104,"x":235,"y":0,"z":234,"t":3.14,"spd":0.25}` | Cartesian goal, millimetres and hand radians, with interpolation |
| 1041 | `{"T":1041,"x":235,"y":0,"z":234,"t":3.14}` | Cartesian goal, no interpolation |
| 105 | `{"T":105}` | Reply `T:1051` with `x` `y` `z` `b` `s` `e` `t` and `torB` `torS` `torE` `torH` |
| 106 | `{"T":106,"cmd":3.14,"spd":0,"acc":0}` | Hand joint, radians. 3.14 grab, 1.57 open |
| 107 | `{"T":107,"tor":200}` | Hand torque limit |
| 108 | `{"T":108,"joint":3,"p":16,"i":0}` | Joint P and I. Joints 1..4 |
| 109 | `{"T":109}` | Reset joint PID |
| 110 | `{"T":110,"xAxisAngle":0}` | Set a new X axis |
| 111 | `{"T":111,"cmd":3000}` | Delay, milliseconds |
| 112 | `{"T":112,"mode":1,"b":60,"s":110,"e":50,"h":50}` | Dynamic torque adaptation. `mode` 0 stops |
| 121 | `{"T":121,"joint":1,"angle":0,"spd":10,"acc":10}` | One joint, degrees |
| 122 | `{"T":122,"b":0,"s":0,"e":90,"h":180,"spd":10,"acc":10}` | All four joints, degrees |
| 123 | `{"T":123,"m":0,"axis":0,"cmd":0,"spd":3}` | Continuous move. `m` 0 angle, 1 xyzt. `cmd` 0 stop, 1 increase, 2 decrease |
| 124 | `{"T":124,"mode":0}` | End effector. 0 gripper, 1 wrist |
| 125 | `{"T":125,"pos":3,"ea":0,"eb":20}` | End-effector mount, millimetres |
| 144 | `{"T":144,"E":60,"Z":24,"R":0}` | UI pose used by the Waveshare page |

`T:113`, `T:114`, and `T:115` are in the catalog and are not handled on this UGV build.

## Lights and OLED

| T | Command | Effect |
|---|---|---|
| 132 | `{"T":132,"IO4":255,"IO5":255}` | PWM 0..255. IO4 is the rover bottom lights, IO5 is the camera light. The two values are independent |
| 3 | `{"T":3,"lineNum":0,"Text":"UGV Rover"}` | One OLED line. Leaves the default layout until `T:-3` |
| -3 | `{"T":-3}` | OLED default layout |
| 32 | `{"T":32,"ip":"192.168.1.42","iface":"wlan0"}` | Pi address. The default layout alternates every 5 s with the ESP Wi-Fi lines. `{"T":32,"ip":""}` clears it |

## Wi-Fi

The ESP's own AP and station are a second path into the same command switch. Modes: 0 off, 1 AP, 2 STA, 3 AP+STA.

| T | Command | Effect |
|---|---|---|
| 401 | `{"T":401,"cmd":3}` | Wi-Fi mode on boot |
| 402 | `{"T":402,"ssid":"name","password":"secret"}` | AP now |
| 403 | `{"T":403,"ssid":"name","password":"secret"}` | STA now |
| 404 | `{"T":404,"ap_ssid":"name","ap_password":"secret","sta_ssid":"name","sta_password":"secret"}` | AP+STA now |
| 405 | `{"T":405}` | Print Wi-Fi status |
| 406 | `{"T":406}` | Write `wifiConfig.json` from the running config |
| 407 | `{"T":407,"mode":3,"ap_ssid":"name","ap_password":"secret","sta_ssid":"name","sta_password":"secret"}` | Write `wifiConfig.json` from this object |
| 408 | `{"T":408}` | Disconnect |

## ESP-NOW

The radio follows peers only while Wi-Fi is in STA or AP+STA. Default mode is follower (`T:301` mode 3), and broadcast drive is allowed until `T:300` mode 0.

| T | Command | Effect |
|---|---|---|
| 300 | `{"T":300,"mode":0,"mac":"00:00:00:00:00:00"}` | `mode` 1 accepts broadcast drive. `mode` 0 ignores it and records one whitelist MAC |
| 301 | `{"T":301,"mode":3}` | 0 none, 1 group leader, 2 single leader, 3 follower |
| 302 | `{"T":302}` | Print this device's MAC |
| 303 | `{"T":303,"mac":"FF:FF:FF:FF:FF:FF"}` | Add a peer |
| 304 | `{"T":304,"mac":"FF:FF:FF:FF:FF:FF"}` | Remove a peer |
| 305 | `{"T":305,"dev":0,"b":0,"s":0,"e":0,"h":0,"cmd":0,"megs":"hello"}` | Send to the peer group |
| 306 | `{"T":306,"mac":"FF:FF:FF:FF:FF:FF","dev":0,"b":0,"s":0,"e":0,"h":0,"cmd":0,"megs":"hello"}` | Send to one MAC. The broadcast MAC sends to every peer |

Incoming ESP-NOW is printed as `{"T":1003,"mac":"FF:FF:FF:FF:FF:FF","megs":"hello!"}`. Send status is `T:1004` with `status` 0 failed, 1 success, 2 init error, 3 bad MAC, 4 add-peer failed, 5 peer added, 6 peer deleted, 7 send error, 8 sent.

## Files, missions, and the board

Files live in LittleFS. Missions are JSON command lines. `boot` runs once at startup, which is where `T:900` stores the robot type.

| T | Command | Effect |
|---|---|---|
| 200 | `{"T":200}` | List files |
| 201 | `{"T":201,"name":"file.txt","content":"text"}` | Create a file |
| 202 | `{"T":202,"name":"file.txt"}` | Read a file |
| 203 | `{"T":203,"name":"file.txt"}` | Delete a file |
| 204 | `{"T":204,"name":"file.txt","content":"text"}` | Append a line |
| 205 | `{"T":205,"name":"file.txt","lineNum":3,"content":"text"}` | Insert a line |
| 206 | `{"T":206,"name":"file.txt","lineNum":3,"content":"text"}` | Replace a line |
| 207 | `{"T":207,"name":"file.txt","lineNum":3}` | Read a line |
| 208 | `{"T":208,"name":"file.txt","lineNum":3}` | Delete a line |
| 220 | `{"T":220,"name":"mission_a","intro":"what it does"}` | Create a mission |
| 221 | `{"T":221,"name":"mission_a"}` | Print the mission |
| 222 | `{"T":222,"name":"mission_a","step":"{\"T\":1,\"L\":0,\"R\":0}"}` | Append a command step. `step` is a JSON string |
| 223 | `{"T":223,"name":"mission_a","spd":0.25}` | Append a step from current feedback |
| 224 | `{"T":224,"name":"mission_a","delay":3000}` | Append a delay, milliseconds |
| 225 | `{"T":225,"name":"mission_a","stepNum":3,"step":"{\"T\":1,\"L\":0,\"R\":0}"}` | Insert a command step |
| 226 | `{"T":226,"name":"mission_a","stepNum":3,"spd":0.25}` | Insert a feedback step |
| 227 | `{"T":227,"name":"mission_a","stepNum":3,"spd":3000}` | Insert a delay. The milliseconds are in `spd` |
| 228 | `{"T":228,"name":"mission_a","stepNum":3,"step":"{\"T\":1,\"L\":0,\"R\":0}"}` | Replace a step with a command |
| 229 | `{"T":229,"name":"mission_a","stepNum":3,"spd":0.25}` | Replace a step from feedback |
| 230 | `{"T":230,"name":"mission_a","stepNum":3,"delay":3000}` | Replace a step with a delay |
| 231 | `{"T":231,"name":"mission_a","stepNum":3}` | Delete a step |
| 241 | `{"T":241,"name":"mission_a","stepNum":3}` | Run one step |
| 242 | `{"T":242,"name":"mission_a","times":3}` | Play the mission. `times` −1 loops |
| 601 | `{"T":601}` | Free flash space |
| 602 | `{"T":602}` | Print the boot mission |
| 603 | `{"T":603}` | Reset the boot mission to an empty intro |
| 604 | `{"T":604}` | Erase NVS and init it again. Use this when Wi-Fi config is corrupt |
