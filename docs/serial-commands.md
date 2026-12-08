# Serial commands

The ESP32 accepts one JSON object per line on the USB serial port at **115200 8N1**. The line must end with `\n`.

```
pio device monitor
```

`platformio.ini` already sets the monitor to 115200. In the Arduino IDE Serial Monitor, set the line ending to **Newline**.

While the base feedback stream is on (the default), the port prints a `T:1001` line about every 50 ms: wheel speed, IMU, odometry in centimetres, and battery voltage in centivolts (`1197` is 11.97 V). That stream is chassis telemetry. Stop it before typing commands, or the replies scroll away:

```json
{"T":131,"cmd":0}
```

`{"T":131,"cmd":1}` turns the stream back on. `{"T":130}` prints one sample.

`T:1` and `T:11` refresh a 3 second watchdog. If neither arrives in that window, both drive motors are set to zero. Change the window with `{"T":136,"cmd":3000}` (milliseconds).

`{"T":0}` is the emergency stop. It sets both wheel speeds to 0 and releases torque on every servo on the bus (ID 254).

## Drive motors

`L` is the left wheel, `R` is the right wheel. Positive is forward. Values outside −2 to 2 m/s are ignored.

| Goal | Command |
|---|---|
| Both wheels forward at 0.2 m/s | `{"T":1,"L":0.2,"R":0.2}` |
| Spin in place (left back, right forward) | `{"T":1,"L":-0.2,"R":0.2}` |
| Stop | `{"T":1,"L":0,"R":0}` |

`T:1` is closed-loop speed. `T:11` is open-loop PWM, −255 to 255, and it turns the speed PID off until the next `T:1`:

```json
{"T":11,"L":80,"R":80}
```

`T:13` is the ROS twist form, linear `X` in m/s and yaw `Z` in rad/s. It writes the same wheel setpoints, and it does not refresh the watchdog:

```json
{"T":13,"X":0.1,"Z":0.3}
```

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

`cmd` 1 holds, `cmd` 0 releases. With no `id`, this applies only to SO-101 IDs 1–6, so the camera servos stay powered:

```json
{"T":508,"cmd":0}
{"T":508,"id":6,"cmd":1}
```

`{"T":508,"id":254,"cmd":0}` releases every servo on the bus, including pan and tilt.

### Pan-tilt angles

These commands address IDs 7 and 8. Pan `X` is −180 to 180 degrees. Tilt `Y` is −30 to 90 degrees. They do not use the SO-101 `pos` field.

```json
{"T":133,"X":0,"Y":0,"SPD":0,"ACC":32}
{"T":134,"X":45,"Y":20,"SX":300,"SY":300}
{"T":135}
```

`T:135` drops torque on pan and tilt for a few milliseconds, then turns it back on, which stops a move.

`{"T":4,"cmd":2}` selects the pan-tilt module until the next reset and starts polling IDs 7 and 8. `{"T":4,"cmd":0}` selects no module. `{"T":900,"main":2,"module":2}` saves UGV Rover plus pan-tilt across reboots. `main` is 1 RaspRover, 2 UGV Rover, 3 UGV Beast. `module` is 0 none, 1 RoArm-M2, 2 pan-tilt.

### Give the pan-tilt servos their IDs

A servo that still has its old ID will collide with the SO-101. Unplug the arm so only the camera servos are on the connector, then:

```json
{"T":501,"raw":1,"new":7}
{"T":501,"raw":2,"new":8}
```

The monitor prints `change: 1 succeed` or `change: 1 failed`. Plug the arm back in and send `{"T":504}` again. The list should be 1–8 with `"so101":1`.

`{"T":502,"id":7}` stores the current position as that servo's middle. That rewrites the servo's zero, so use it only when the joint is physically where you want centre.
