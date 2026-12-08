// SO-101 (The Robot Studio / LeRobot) on the existing servo bus.
// Six STS3215 servos, factory baud 1000000:
//   1 shoulder_pan
//   2 shoulder_lift
//   3 elbow_flex
//   4 wrist_flex
//   5 wrist_roll
//   6 gripper
//
// Host JSON (115200), one object per line:
//   {"T":504}                                         scan IDs 1..32
//   {"T":504,"max":16}
//   {"T":505}                                         read every servo from the last scan
//   {"T":505,"id":6}                                  read one servo
//   {"T":506,"id":6,"pos":2048,"spd":600,"acc":20}    goal in ticks (0..4095)
//   {"T":506,"id":1,"deg":180}                        goal in servo degrees (0..360)
//   {"T":507,"pos":[2048,2048,2048,2048,2048,2048],"spd":600,"acc":20}
//   {"T":507,"deg":[180,180,180,180,180,180]}
//   {"T":508,"cmd":0}                                 torque off SO-101 IDs 1..6
//   {"T":508,"id":6,"cmd":1}                          torque on one servo
//   {"T":508,"id":254,"cmd":0}                        torque off every servo on the bus
//   {"T":509,"cmd":1}                                 raw Feetech bridge at 1000000
//   {"T":509,"cmd":0}                                 leave the bridge (send this at 1000000)
//
// Degrees are the servo frame: ticks * 360 / 4096. 2048 ticks is 180 degrees.
// Homing offset already lives in the servo, so this matches Present_Position.

#include <math.h>
#include <esp_task_wdt.h>

#define SO101_JOINTS 6
#define SO101_SCAN_TIMEOUT_MS 15

bool busServoOnline[MAX_SERVO_ID + 1];
uint8_t busServoCount = 0;
bool busScanDone = false;
bool so101Ready = false;

const char* so101JointName(uint8_t id) {
  switch (id) {
    case 1: return "shoulder_pan";
    case 2: return "shoulder_lift";
    case 3: return "elbow_flex";
    case 4: return "wrist_flex";
    case 5: return "wrist_roll";
    case 6: return "gripper";
    default: return "";
  }
}

int so101DegToTicks(float deg) {
  deg = fmod(deg, 360.0f);
  if (deg < 0) {
    deg += 360.0f;
  }
  int ticks = (int)lround(deg * 4096.0f / 360.0f);
  if (ticks >= 4096) {
    ticks = 4095;
  }
  if (ticks < 0) {
    ticks = 0;
  }
  return ticks;
}

void so101PrintHttp() {
  String out;
  serializeJson(jsonInfoHttp, out);
  Serial.println(out);
}

void so101ScanBus(uint8_t maxId) {
  if (maxId < 1) {
    maxId = 1;
  }
  if (maxId > MAX_SERVO_ID) {
    maxId = MAX_SERVO_ID;
  }

  unsigned long savedTimeout = st.IOTimeOut;
  st.IOTimeOut = SO101_SCAN_TIMEOUT_MS;
  busServoCount = 0;
  for (uint8_t id = 1; id <= MAX_SERVO_ID; id++) {
    bool online = false;
    if (id <= maxId) {
      online = (st.Ping(id) == id);
    }
    busServoOnline[id] = online;
    if (online) {
      busServoCount++;
    }
  }
  st.IOTimeOut = savedTimeout;

  so101Ready = true;
  for (uint8_t id = 1; id <= SO101_JOINTS; id++) {
    if (!busServoOnline[id]) {
      so101Ready = false;
      break;
    }
  }
  busScanDone = true;
}

void so101ReportScan() {
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 504;
  jsonInfoHttp["n"] = busServoCount;
  JsonArray ids = jsonInfoHttp.createNestedArray("id");
  for (uint8_t id = 1; id <= MAX_SERVO_ID; id++) {
    if (busServoOnline[id]) {
      ids.add(id);
    }
  }
  jsonInfoHttp["so101"] = so101Ready ? 1 : 0;
  so101PrintHttp();
}

void so101ReadServo(int id) {
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 505;
  jsonInfoHttp["id"] = id;
  if (id < 1 || id > 253) {
    jsonInfoHttp["ok"] = 0;
    so101PrintHttp();
    return;
  }
  const char* name = so101JointName(id);
  if (name[0] == '\0') {
    if (id == GIMBAL_TILT_ID) {
      name = "tilt";
    } else if (id == GIMBAL_PAN_ID) {
      name = "pan";
    }
  }
  if (name[0] != '\0') {
    jsonInfoHttp["name"] = name;
  }

  if (st.FeedBack(id) == -1) {
    jsonInfoHttp["ok"] = 0;
    if (id >= 1 && id <= MAX_SERVO_ID) {
      busServoOnline[id] = false;
    }
  } else {
    int pos = st.ReadPos(-1);
    jsonInfoHttp["ok"] = 1;
    jsonInfoHttp["pos"] = pos;
    jsonInfoHttp["deg"] = pos * 360.0 / 4096.0;
    jsonInfoHttp["spd"] = st.ReadSpeed(-1);
    jsonInfoHttp["load"] = st.ReadLoad(-1);
    jsonInfoHttp["v"] = st.ReadVoltage(-1) / 10.0;
    jsonInfoHttp["temp"] = st.ReadTemper(-1);
    if (id >= 1 && id <= MAX_SERVO_ID) {
      busServoOnline[id] = true;
    }
  }
  so101PrintHttp();
}

void so101ReadAll() {
  if (!busScanDone) {
    so101ScanBus(MAX_SERVO_ID);
    so101ReportScan();
  }
  uint8_t reported = 0;
  for (uint8_t id = 1; id <= MAX_SERVO_ID; id++) {
    if (busServoOnline[id]) {
      so101ReadServo(id);
      reported++;
    }
  }
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 505;
  jsonInfoHttp["n"] = reported;
  jsonInfoHttp["so101"] = so101Ready ? 1 : 0;
  so101PrintHttp();
}

int so101CmdSpeed() {
  if (!jsonCmdReceive.containsKey("spd")) {
    return 600;
  }
  return constrain(jsonCmdReceive["spd"].as<int>(), 0, 3400);
}

int so101CmdAcc() {
  if (!jsonCmdReceive.containsKey("acc")) {
    return 20;
  }
  return constrain(jsonCmdReceive["acc"].as<int>(), 0, 254);
}

void so101MoveOne() {
  int id = jsonCmdReceive["id"] | 0;
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 506;
  jsonInfoHttp["id"] = id;

  bool havePos = jsonCmdReceive.containsKey("pos");
  bool haveDeg = jsonCmdReceive.containsKey("deg");
  if (id < 1 || id > 253 || (!havePos && !haveDeg)) {
    jsonInfoHttp["ok"] = 0;
    so101PrintHttp();
    return;
  }

  int ticks = havePos
    ? constrain(jsonCmdReceive["pos"].as<int>(), 0, 4095)
    : so101DegToTicks(jsonCmdReceive["deg"].as<float>());
  st.WritePosEx(id, ticks, so101CmdSpeed(), so101CmdAcc());

  jsonInfoHttp["ok"] = 1;
  jsonInfoHttp["pos"] = ticks;
  jsonInfoHttp["deg"] = ticks * 360.0 / 4096.0;
  so101PrintHttp();
}

void so101MoveGroup() {
  bool usePos = jsonCmdReceive.containsKey("pos");
  bool useDeg = jsonCmdReceive.containsKey("deg");
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 507;

  if (!usePos && !useDeg) {
    jsonInfoHttp["ok"] = 0;
    so101PrintHttp();
    return;
  }

  JsonArray arr = usePos
    ? jsonCmdReceive["pos"].as<JsonArray>()
    : jsonCmdReceive["deg"].as<JsonArray>();
  int nIn = arr.size();
  if (nIn > SO101_JOINTS) {
    nIn = SO101_JOINTS;
  }

  u8 ids[SO101_JOINTS];
  s16 goal[SO101_JOINTS];
  u16 spds[SO101_JOINTS];
  u8 accs[SO101_JOINTS];
  uint8_t n = 0;
  int spd = so101CmdSpeed();
  int acc = so101CmdAcc();

  for (int i = 0; i < nIn; i++) {
    if (arr[i].isNull()) {
      continue;
    }
    int ticks = usePos
      ? constrain(arr[i].as<int>(), 0, 4095)
      : so101DegToTicks(arr[i].as<float>());
    ids[n] = i + 1;
    goal[n] = ticks;
    spds[n] = spd;
    accs[n] = acc;
    n++;
  }

  if (n == 0) {
    jsonInfoHttp["ok"] = 0;
    so101PrintHttp();
    return;
  }

  st.SyncWritePosEx(ids, n, goal, spds, accs);
  jsonInfoHttp["ok"] = 1;
  jsonInfoHttp["n"] = n;
  so101PrintHttp();
}

void so101Torque() {
  int cmd = (jsonCmdReceive["cmd"] | 0) ? 1 : 0;
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = 508;
  jsonInfoHttp["cmd"] = cmd;

  // No id: only the SO-101 joints. ID 254 still reaches every servo on the bus,
  // including the pan-tilt pair.
  if (!jsonCmdReceive.containsKey("id")) {
    for (uint8_t id = 1; id <= SO101_JOINTS; id++) {
      st.EnableTorque(id, cmd);
    }
    jsonInfoHttp["name"] = "so101";
    jsonInfoHttp["n"] = SO101_JOINTS;
    jsonInfoHttp["ok"] = 1;
    so101PrintHttp();
    return;
  }

  int id = jsonCmdReceive["id"].as<int>();
  if (id < 1 || id > 254) {
    jsonInfoHttp["id"] = id;
    jsonInfoHttp["ok"] = 0;
    so101PrintHttp();
    return;
  }
  st.EnableTorque(id, cmd);
  jsonInfoHttp["id"] = id;
  jsonInfoHttp["ok"] = 1;
  so101PrintHttp();
}

// Byte bridge between the host UART and the servo bus.
// Host procedure:
//   1. At 115200, send {"T":509,"cmd":1}
//   2. Read the ack, then reopen the port at 1000000.
//   3. Speak the Feetech STS protocol (LeRobot / Feetech tools).
//   4. Send {"T":509,"cmd":0} at 1000000, read the ack, reopen at 115200.
// A board reset also leaves the bridge.
void so101EnterBridge() {
  Serial.println("{\"T\":509,\"cmd\":1,\"baud\":1000000}");
  Serial.flush();
  delay(50);

  Serial.end();
  delay(10);
  Serial.setRxBufferSize(2048);
  Serial.begin(1000000);
  delay(5);
  while (Serial.available()) {
    Serial.read();
  }
  while (Serial1.available()) {
    Serial1.read();
  }

  const char exitCmd[] = "{\"T\":509,\"cmd\":0}";
  const uint8_t exitLen = sizeof(exitCmd) - 1;
  uint8_t match = 0;
  uint8_t held[32];
  uint8_t heldN = 0;

  while (true) {
    esp_task_wdt_reset();

    while (Serial.available()) {
      int value = Serial.read();
      if (value < 0) {
        break;
      }
      uint8_t b = (uint8_t)value;
      if (b == (uint8_t)exitCmd[match]) {
        held[heldN++] = b;
        match++;
        if (match == exitLen) {
          unsigned long t0 = millis();
          while (millis() - t0 < 15) {
            if (!Serial.available()) {
              continue;
            }
            char c = Serial.peek();
            if (c == '\r' || c == '\n') {
              Serial.read();
            } else {
              break;
            }
          }
          Serial.println("{\"T\":509,\"cmd\":0,\"baud\":115200}");
          Serial.flush();
          delay(30);
          Serial.end();
          delay(10);
          Serial.begin(115200);
          return;
        }
      } else {
        if (heldN) {
          Serial1.write(held, heldN);
          heldN = 0;
        }
        match = 0;
        if (b == (uint8_t)exitCmd[0]) {
          held[0] = b;
          heldN = 1;
          match = 1;
        } else {
          Serial1.write(b);
        }
      }
    }

    while (Serial1.available()) {
      Serial.write(Serial1.read());
    }
    yield();
  }
}
