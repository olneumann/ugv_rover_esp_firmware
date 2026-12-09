// Prefix is the kind of file, the rest is the job:
//   cfg_  board pins and the JSON command catalog
//   dev_  one peripheral family, including its init
//   net_  Wi-Fi / HTTP / ESP-NOW, and the page it serves
//   fs_   flash storage
//   app_  missions, then the command switch (included last)
//
// setup() calls those inits in the original boot order. LittleFS is mounted
// before Wi-Fi reads it, and the boot mission runs after the devices it commands.

#include "cfg_board.h"
#include "cfg_cmd.h"
#include "dev_sense.h"
#include "dev_ui.h"
#include "fs_store.h"
#include "dev_drive.h"
#include "dev_arm.h"
#include "app_mission.h"
#include "net_link.h"
#include "app_dispatch.h"

void setup() {
  boardInit();
  senseInit();
  driveInitProfile();
  uiInit();
  storeInit();
  driveInitPins();
  armInit();
  linkInit();
  senseCalibrate();
  linkShowIdentity();
  driveInitWheels();
  uiShowMac();
  missionBoot();
}

void loop() {
  sensePoll();
  serialCtrl();
  server.handleClient();
  armPoll();
  if (runNewJsonCmd) {
    jsonCmdReceiveHandler();
    jsonCmdReceive.clear();
    runNewJsonCmd = false;
  }
  drivePoll();
  oledPagePoll();
  oledInfoUpdate();
  if (baseFeedbackFlow) {
    baseInfoFeedback();
  }
  heartBeatCtrl();
}
