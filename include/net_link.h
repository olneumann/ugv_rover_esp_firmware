#pragma once
// net_link.h — Wi-Fi, HTTP, and ESP-NOW. linkInit() / linkShowIdentity().

#include <WiFi.h>
#include <esp_mac.h>
#include <esp_wifi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <esp_now.h>
#include <LittleFS.h>

// wifi ctrl functions.
// you can refer to this website below to upload a config file to ESP32 Flash.
// https://randomnerdtutorials.com/install-esp32-filesystem-uploader-arduino-ide/

// libraries:
// #include <LittleFS.h>
// #include <WIFI.h>
// #include <ArduinoJson.h>

// you need to init Serial.
// bool InfoPrint = true;

// wifi config
// wifi mode on boot.
// 0: OFF (you need to use uart-command or upload a new wifiConfig.json to turn it on again)
// 1: AP (default mode as a brand new product)
// 2: STA
// 3: AP+STA (default mode after first wifi connection succeed)
byte WIFI_MODE_ON_BOOT = 1;
const char* sta_ssid = "none";
const char* sta_password = "none";
const char* ap_ssid = "rm-d2-esp";
const char* ap_password = "12345678";

// true: change the WIFI_MODE_ON_BOOT to 3 when first STA mode succeed.
bool defaultModeToAPSTA = true;

// wifiConfig.yaml example:
// wifi_mode_on_boot:3
// sta_ssid:"WIFI_NAME"
// sta_ssid:"WIFI_PASSWORD"
// ap_ssid:"WIFI_NAME"
// ap_ssid:"WIFI_PASSWORD"
File wifiConfigYaml;

// other args:
unsigned long connectionStartTime;
unsigned long connectionTimeout = 15000;
byte WIFI_CURRENT_MODE = -1;
IPAddress localIP;
DNSServer dnsServer;
DynamicJsonDocument wifiDoc(256);
bool wifiConfigFound = false;

// update oled accroding to wifi settings.
void updateOledWifiInfo() {
  switch (WIFI_CURRENT_MODE) {
    case 0:
      screenLine_0 = "AP: OFF";
      screenLine_1 = "ST: OFF";
      break;
    case 1:
      screenLine_0 = String("AP:") + ap_ssid;
      screenLine_1 = localIP.toString();
      break;
    case 2:
      screenLine_0 = "AP: OFF";
      screenLine_1 = String("ST:") + localIP.toString();
      break;
    case 3:
      screenLine_0 = String("AP:") + ap_ssid;
      screenLine_1 = String("ST:") + localIP.toString();
      break;
  }
  oled_update();
}

// load the wifiConfig.json form Flash.
// the file name is wifiConfig.json in root path.
bool loadWifiConfig() {
  wifiConfigYaml = LittleFS.open("/wifiConfig.json", "r");
  if (wifiConfigYaml) {
    if (InfoPrint == 1) {
      Serial.println("/wifiConfig.json load succeed.");
    }

    String line = wifiConfigYaml.readStringUntil('\n');

    // parse the YAML file using ArduinoJson.
    deserializeJson(wifiDoc, line);

    // read configuration values.
    WIFI_MODE_ON_BOOT = wifiDoc["wifi_mode_on_boot"];
    sta_ssid = wifiDoc["sta_ssid"];
    sta_password = wifiDoc["sta_password"];
    ap_ssid = wifiDoc["ap_ssid"];
    ap_password = wifiDoc["ap_password"];

    if (InfoPrint == 1) {
      Serial.println(line);
    }

    wifiConfigYaml.close();
    wifiConfigFound = true;
    jsonInfoHttp.clear();
    jsonInfoHttp["ip"] = "/wifiConfig.json load succeed.";
    jsonInfoHttp["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
    jsonInfoHttp["sta_ssid"] = sta_ssid;
    jsonInfoHttp["sta_password"] = sta_password;
    jsonInfoHttp["ap_ssid"] = ap_ssid;
    jsonInfoHttp["ap_password"] = ap_password;
    return true;

  } else {
    if (InfoPrint == 1) {
      Serial.println("cound not found wifiConfig.json.");
    }
    wifiConfigFound = false;
    return false;
  }
}

// get the ip address.
IPAddress getIPAddress(byte inputMode) {
  localIP = WiFi.localIP();
  if (InfoPrint == 1) {
    Serial.print("IP: ");
    Serial.println(localIP.toString());
  }

  jsonInfoHttp.clear();
  jsonInfoHttp["ip"] = localIP.toString();
  return localIP;
}

// create a wifiConfig.json file
// from the args already be using.
bool createWifiConfigFileByStatus() {
  if (WIFI_MODE_ON_BOOT != 0 || WIFI_MODE_ON_BOOT != -1) {
    wifiDoc.clear();
    wifiDoc["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
    wifiDoc["sta_ssid"] = sta_ssid;
    wifiDoc["sta_password"] = sta_password;
    wifiDoc["ap_ssid"] = ap_ssid;
    wifiDoc["ap_password"] = ap_password;

    File configFile = LittleFS.open("/wifiConfig.json", "w");
    if (configFile) {
      serializeJson(wifiDoc, configFile);
      configFile.close();
      if (InfoPrint == 1) {
        Serial.println("/wifiConfig.json created.");
      }
      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "/wifiConfig.json created.";
      jsonInfoHttp["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
      jsonInfoHttp["sta_ssid"] = sta_ssid;
      jsonInfoHttp["sta_password"] = sta_password;
      jsonInfoHttp["ap_ssid"] = ap_ssid;
      jsonInfoHttp["ap_password"] = ap_password;
      return true;
    } else {
      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "/wifiConfig.json open failed.";
      return false;
    }
  } else {
    jsonInfoHttp.clear();
    jsonInfoHttp["info"] = "not for this wifi_mode_on_boot.";
    return false;
  }
}

// After softAP(): give clients a DHCP lease and a DNS server, and keep the
// beacon valid. softAP() zeroes dtim_period, and a phone that gets no DNS
// treats the network as dead and will not open the access-point address.
void finishPhoneAp() {
  wifi_config_t apConf;
  if (esp_wifi_get_config(WIFI_IF_AP, &apConf) == ESP_OK) {
    apConf.ap.dtim_period = 1;
    apConf.ap.beacon_interval = 100;
    apConf.ap.pmf_cfg.required = false;
    esp_wifi_set_config(WIFI_IF_AP, &apConf);
  }
  WiFi.softAPbandwidth(WIFI_BW20);
  esp_wifi_set_ps(WIFI_PS_NONE);

  IPAddress apIP(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  // 4th argument is the first DHCP address. 5th is the DNS server offered
  // to the phone. Both must be set or the phone has no route to this device.
  WiFi.softAPConfig(apIP, apIP, subnet, IPAddress(192, 168, 4, 2), apIP);
  localIP = WiFi.softAPIP();
  dnsServer.start(53, "*", localIP);
}

// Phone-visible access point.
// A station interface left enabled turns on modem sleep and may scan a
// saved network, which moves this AP's channel. Phones then refuse the join.
// persistent(false) has to be set before the radio starts.
bool startAccessPoint(const char* input_ssid, const char* input_password) {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);
  WiFi.mode(WIFI_AP);
  // setSleep() does not reach the driver until the STA interface is up.
  esp_wifi_set_ps(WIFI_PS_NONE);
  if (!WiFi.softAP(input_ssid, input_password, 1, 0, 4)) {
    if (InfoPrint == 1) {
      Serial.println("AP start failed.");
    }
    return false;
  }
  finishPhoneAp();
  return true;
}

// set wifi as AP mode.
bool wifiModeAP(const char* input_ssid, const char* input_password) {
  if (InfoPrint == 1) {
    Serial.println("wifi mode on boot: AP");
  }
  bool apStarted = startAccessPoint(input_ssid, input_password);
  if (InfoPrint == 1) {
    Serial.println("AP mode starts...");
    Serial.print("SSID: ");
    Serial.println(input_ssid);
    Serial.print("Password: ");
    Serial.println(input_password);
    Serial.print("AP Address: ");
    Serial.println(localIP);
  }
  WIFI_CURRENT_MODE = 1;
  ap_ssid = input_ssid;
  ap_password = input_password;

  updateOledWifiInfo();

  jsonInfoHttp.clear();
  jsonInfoHttp["info"] = "AP mode starts";
  jsonInfoHttp["ap_ssid"] = ap_ssid;
  jsonInfoHttp["ap_password"] = ap_password;

  return apStarted;
}

// set wifi as STA mode.
bool wifiModeSTA(const char* input_ssid, const char* input_password) {
  WiFi.persistent(false);
  WiFi.disconnect(true, true);
  if (InfoPrint == 1) {
    Serial.println("wifi mode on boot: STA");
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(input_ssid, input_password);
  connectionStartTime = millis();

  if (InfoPrint == 1) {
    Serial.println("STA mode starts: connecting to ");
    Serial.println(input_ssid);
  }
  while (WiFi.status() != WL_CONNECTED) {
    unsigned long currentTime = millis();
    if (InfoPrint == 1) {
      Serial.print(".");
    }
    delay(500);

    if (currentTime - connectionStartTime >= connectionTimeout) {
      WIFI_CURRENT_MODE = -1;
      if (InfoPrint == 1) {
        Serial.println(".");
        Serial.println("STA connection timeout.");
      }
      wifiModeAP(ap_ssid, ap_password);
      updateOledWifiInfo();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "STA connection timeout.";

      return false;
      break;
    }
  }

  if (InfoPrint == 1) {
    Serial.println(".");
    Serial.println("STA connection succeed.");
  }
  WIFI_CURRENT_MODE = 2;
  getIPAddress(WIFI_CURRENT_MODE);
  sta_ssid = input_ssid;
  sta_password = input_password;

  jsonInfoHttp.clear();
  jsonInfoHttp["info"] = "STA connection succeed.";
  jsonInfoHttp["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
  jsonInfoHttp["sta_ssid"] = sta_ssid;
  jsonInfoHttp["sta_password"] = sta_password;
  jsonInfoHttp["ap_ssid"] = ap_ssid;
  jsonInfoHttp["ap_password"] = ap_password;

  if (defaultModeToAPSTA && !wifiConfigFound) {
    WIFI_MODE_ON_BOOT = 3;
    if (InfoPrint == 1) {
      Serial.println("[default] wifi mode on boot: AP+STA");
    }
    jsonInfoHttp["info"] = "[default] wifi mode on boot: AP+STA";
    createWifiConfigFileByStatus();
  }
  updateOledWifiInfo();

  return true;
}

// set wifi as AP+STA mode.
bool wifiModeAPSTA(const char* input_ap_ssid, const char* input_ap_password,
                   const char* input_sta_ssid, const char* input_sta_password) {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setSleep(false);
  WiFi.disconnect(true, true);
  if (InfoPrint == 1) {
    Serial.println("wifi mode on boot: AP+STA");
  }
  WiFi.mode(WIFI_AP_STA);
  esp_wifi_set_ps(WIFI_PS_NONE);
  // Station join stays on the AP channel so the beacon does not hop.
  WiFi.softAP(input_ap_ssid, input_ap_password, 1);
  finishPhoneAp();
  if (InfoPrint == 1) {
    Serial.println("AP/AP+STA mode starts...");
    Serial.print("AP SSID: ");
    Serial.println(input_ap_ssid);
    Serial.print("AP Password: ");
    Serial.println(input_ap_password);
    Serial.print("AP Address: ");
    Serial.println(WiFi.softAPIP());
  }
  ap_ssid = input_ap_ssid;
  ap_password = input_ap_password;

  WiFi.begin(input_sta_ssid, input_sta_password, 1);
  connectionStartTime = millis();

  if (InfoPrint == 1) {
    Serial.print("STA/AP+STA mode starts: connecting to ");
    Serial.println(input_sta_ssid);
  }
  while (WiFi.status() != WL_CONNECTED) {
    unsigned long currentTime = millis();
    if (InfoPrint == 1) {
      Serial.print(".");
    }
    delay(500);

    if (currentTime - connectionStartTime >= connectionTimeout) {
      WIFI_CURRENT_MODE = -1;
      if (InfoPrint == 1) {
        Serial.println(".");
        Serial.println("STA connection timeout.");
      }
      wifiModeAP(ap_ssid, ap_password);
      updateOledWifiInfo();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "STA connection timeout.";

      return false;
      break;
    }
  }

  if (InfoPrint == 1) {
    Serial.println("STA connection succeed.");
  }
  WIFI_CURRENT_MODE = 3;
  getIPAddress(WIFI_CURRENT_MODE);
  sta_ssid = input_sta_ssid;
  sta_password = input_sta_password;
  if (defaultModeToAPSTA && !wifiConfigFound) {
    WIFI_MODE_ON_BOOT = 3;
    if (InfoPrint == 1) {
      Serial.println("[default] wifi mode on boot: AP+STA");
    }
    createWifiConfigFileByStatus();
  }
  updateOledWifiInfo();

  jsonInfoHttp.clear();
  jsonInfoHttp["info"] = "STA connection succeed.";
  jsonInfoHttp["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
  jsonInfoHttp["sta_ssid"] = sta_ssid;
  jsonInfoHttp["sta_password"] = sta_password;
  jsonInfoHttp["ap_ssid"] = ap_ssid;
  jsonInfoHttp["ap_password"] = ap_password;

  return true;
}

// disconnect wifi.
void wifiStop() {
  WiFi.disconnect();
  WIFI_CURRENT_MODE = 0;
  WiFi.mode(WIFI_AP_STA);
  updateOledWifiInfo();
}

// wifi mode on boot starts.
bool wifiModeOnBoot() {
  bool funcStatus = false;
  switch (WIFI_MODE_ON_BOOT) {
    case 0:
      if (InfoPrint == 1) {
        Serial.println("wifi mode on boot: OFF");
      }
      funcStatus = true;
      WIFI_CURRENT_MODE = 0;
      WiFi.mode(WIFI_AP_STA);
      break;
    case 1:
      funcStatus = wifiModeAP(ap_ssid, ap_password);
      break;
    case 2:
      funcStatus = wifiModeSTA(sta_ssid, sta_password);
      break;
    case 3:
      funcStatus = wifiModeAPSTA(ap_ssid, ap_password, sta_ssid, sta_password);
      break;
  }
  return funcStatus;
}

// change the WIFI_MODE_ON_BOOT.
void configWifiModeOnBoot(byte inputMode) {
  WIFI_MODE_ON_BOOT = inputMode;
  if (InfoPrint == 1) {
    Serial.print("wifi_mode_on_boot: ");
    Serial.println(WIFI_MODE_ON_BOOT);
  }
  createWifiConfigFileByStatus();
}

// create a wifiConfig.json file
// from the args input.
void createWifiConfigFileByInput(byte inputMode, const char* inputApSsid,
                                 const char* inputApPassword, const char* inputStaSsid,
                                 const char* inputStaPassword) {
  WIFI_MODE_ON_BOOT = inputMode;
  wifiModeAPSTA(inputApSsid, inputApPassword, inputStaSsid, inputStaPassword);
  if (InfoPrint == 1) {
    Serial.print("wifi_mode_on_boot: ");
    Serial.println(WIFI_MODE_ON_BOOT);
  }
  createWifiConfigFileByStatus();
}

// wifi information feedback.
void wifiStatusFeedback() {
  wifiDoc["ip"] = localIP.toString();
  wifiDoc["rssi"] = WiFi.RSSI();
  serializeJson(wifiDoc, Serial);

  jsonInfoHttp.clear();
  jsonInfoHttp["ip"] = wifiDoc["ip"];
  jsonInfoHttp["rssi"] = wifiDoc["rssi"];
  jsonInfoHttp["wifi_mode_on_boot"] = WIFI_MODE_ON_BOOT;
  jsonInfoHttp["sta_ssid"] = sta_ssid;
  jsonInfoHttp["sta_password"] = sta_password;
  jsonInfoHttp["ap_ssid"] = ap_ssid;
  jsonInfoHttp["ap_password"] = ap_password;
  jsonInfoHttp["mac"] = thisMacStr;
}

// wifi init.
void initWifi() {
  WiFi.persistent(false);
  WiFi.setSleep(false);
  loadWifiConfig();
  wifiModeOnBoot();
}
const int MAX_FOLLOWERS = 10; // Maximum number of follower devices

typedef struct struct_message {
  byte devCode;
  float base;
  float shoulder;
  float elbow;
  float hand;
  byte cmd;
  char message[210];
} struct_message;

struct_message espNowMessage;
struct_message espNowMegsRecv;
esp_now_peer_info_t peerInfo;

#define ESP_NOW_CHANNEL 0
#define ESP_NOW_ENCRYPT false

uint8_t thisDevMac[6];
uint8_t singleFollowerDev[6];

// input a mac[6]:{0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}
// return String: "FF:FF:FF:FF:FF:FF"
String macToString(uint8_t mac[6]) {
  char macStr[18]; // 6 pairs of 2 characters + null terminator
  snprintf(macStr, sizeof(macStr), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3],
           mac[4], mac[5]);
  return String(macStr);
}

void getThisDevMacAddress() {
  // WiFi.macAddress() reads the station interface. That interface is off in
  // AP-only mode, so the call returns nothing and the OLED stays at all zeros.
  if (esp_read_mac(thisDevMac, ESP_MAC_WIFI_STA) != ESP_OK) {
    memset(thisDevMac, 0, sizeof(thisDevMac));
  }

  thisMacStr = macToString(thisDevMac);

  jsonInfoHttp.clear();
  jsonInfoHttp["mac"] = thisMacStr;

  Serial.println(thisMacStr);
}

void changeEspNowMode(byte inputMode) {
  switch (inputMode) {
    case 0:
      espNowMode = inputMode;
      if (InfoPrint == 1) {
        Serial.println("esp-now mode: none");
      }
      screenLine_3 = "ESP-NOW: NONE";
      oled_update();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "esp-now mode: none";

      break;
    case 1:
      espNowMode = inputMode;
      espNowMessage.cmd = 0;
      if (InfoPrint == 1) {
        Serial.println("esp-now mode: flow-leader(group)");
      }
      screenLine_3 = "ESP-NOW: F-LEADER-B";
      oled_update();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "esp-now mode: flow-leader(group)";

      break;
    case 2:
      espNowMode = inputMode;
      espNowMessage.cmd = 0;
      if (InfoPrint == 1) {
        Serial.println("esp-now mode: flow-leader(single)");
      }
      screenLine_3 = "ESP-NOW: F-LEADER-S";
      oled_update();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "esp-now mode: flow-leader(single)";

      break;
    case 3:
      espNowMode = inputMode;
      if (InfoPrint == 1) {
        Serial.println("esp-now mode: follower");
      }
      screenLine_3 = "ESP-NOW: > FOLLOWER <";
      oled_update();

      jsonInfoHttp.clear();
      jsonInfoHttp["info"] = "esp-now mode: follower";

      break;
  }
}

// callback when data is sent
void OnDataSent(const wifi_tx_info_t* tx_info, esp_now_send_status_t status) {
  const uint8_t* mac_addr = (tx_info != nullptr) ? tx_info->des_addr : nullptr;
  char macStr[18] = "??:??:??:??:??:??";
  if (mac_addr != nullptr) {
    snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x", mac_addr[0], mac_addr[1],
             mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  }

  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["mac"] = macStr;
  jsonInfoHttp["status"] = (status == ESP_NOW_SEND_SUCCESS ? 1 : 0);
  jsonInfoHttp["megs"] = (status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void macStringToByteArray(const String& macString, uint8_t* byteArray) {
  for (int i = 0; i < 6; i++) {
    byteArray[i] = strtol(macString.substring(i * 3, i * 3 + 2).c_str(), NULL, 16);
  }
  return;
}

void OnDataRecv(const esp_now_recv_info_t* info, const unsigned char* incomingData, int len) {
  const uint8_t* mac = info->src_addr;
  if (espNowMode != 3) {
    return;
  }

  memcpy(&espNowMegsRecv, incomingData, sizeof(espNowMegsRecv));
  if (espNowMegsRecv.cmd == 3) {
    char macStr[18];
    snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2],
             mac[3], mac[4], mac[5]);

    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_RECV;
    jsonInfoHttp["mac"] = macStr;
    jsonInfoHttp["megs"] = espNowMegsRecv.message;

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
  }

  if (!ctrlByBroadcast) {
    if (memcmp(mac, mac_whitelist_broadcast, 6) != 0) {
      return;
    }
  }

  switch (espNowMegsRecv.cmd) {
    case 0: {
      RoArmM2_allJointAbsCtrl(espNowMegsRecv.base, espNowMegsRecv.shoulder, espNowMegsRecv.elbow,
                              espNowMegsRecv.hand, 0, 0);
      break;
    }
    case 1: {
      DeserializationError err = deserializeJson(jsonCmdReceive, espNowMegsRecv.message);
      if (err == DeserializationError::Ok) {
        jsonCmdReceiveHandler();
      };
      break;
    }
    case 2: {
      DeserializationError err = deserializeJson(jsonCmdReceive, espNowMegsRecv.message);
      if (err == DeserializationError::Ok) {
        runNewJsonCmd = true;
      };
      break;
    }
  }
}

void initEspNow() {
  if (esp_now_init() != ESP_OK) {
    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
    jsonInfoHttp["status"] = 2;
    jsonInfoHttp["megs"] = "Error initializing ESP-NOW";

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
    return;
  }

  // register esp-now sending call back function.
  esp_now_register_send_cb(OnDataSent);

  // register esp-now receving call back function.
  esp_now_register_recv_cb(OnDataRecv);

  // register peer
  peerInfo.channel = ESP_NOW_CHANNEL;
  peerInfo.encrypt = ESP_NOW_ENCRYPT;
}

void registerNewFollowerToPeer(String inputMac) {
  if (inputMac.length() != 17) {
    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
    jsonInfoHttp["status"] = 3;
    jsonInfoHttp["megs"] = "invalid MAC address format.";

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
    return;
  }

  uint8_t macArray[6];
  macStringToByteArray(inputMac, macArray);
  for (int i = 0; i < 6; i++) {
    singleFollowerDev[i] = macArray[i];
  }
  memcpy(peerInfo.peer_addr, macArray, 6);
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
    jsonInfoHttp["status"] = 4;
    jsonInfoHttp["megs"] = "Failed to add peer.";
    jsonInfoHttp["mac"] = inputMac;

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
    return;
  }
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = 5;
  jsonInfoHttp["megs"] = "add peer.";
  jsonInfoHttp["mac"] = inputMac;

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void deleteFollower(String inputMac) {
  if (inputMac.length() != 17) {
    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
    jsonInfoHttp["status"] = 3;
    jsonInfoHttp["megs"] = "invalid MAC address format.";

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
    return;
  }

  uint8_t macArray[6];
  macStringToByteArray(inputMac, macArray);
  esp_now_del_peer(macArray);

  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = 6;
  jsonInfoHttp["megs"] = "delete peer.";
  jsonInfoHttp["mac"] = inputMac;

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void espNowGroupSend(byte devCodeIn, float bIn, float sIn, float eIn, float hIn, byte cmdIn,
                     String messageIn) {
  espNowMessage.devCode = devCodeIn;
  espNowMessage.base = bIn;
  espNowMessage.shoulder = sIn;
  espNowMessage.elbow = eIn;
  espNowMessage.hand = hIn;
  espNowMessage.cmd = cmdIn;
  strcpy(espNowMessage.message, messageIn.c_str());

  esp_err_t result = esp_now_send(0, (uint8_t*)&espNowMessage, sizeof(struct_message));
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = (result == ESP_OK ? 8 : 7);
  jsonInfoHttp["megs"] = (result == ESP_OK ? "sent with success." : "error sending the data.");

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void espNowSingleDevSend(String inputMac, byte devCodeIn, float bIn, float sIn, float eIn,
                         float hIn, byte cmdIn, String messageIn) {
  if (inputMac.length() != 17) {
    jsonInfoHttp.clear();
    jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
    jsonInfoHttp["status"] = 3;
    jsonInfoHttp["megs"] = "invalid MAC address format.";

    String getInfoJsonString;
    serializeJson(jsonInfoHttp, getInfoJsonString);
    Serial.println(getInfoJsonString);
    return;
  }

  espNowMessage.devCode = devCodeIn;
  espNowMessage.base = bIn;
  espNowMessage.shoulder = sIn;
  espNowMessage.elbow = eIn;
  espNowMessage.hand = hIn;
  espNowMessage.cmd = cmdIn;
  strcpy(espNowMessage.message, messageIn.c_str());

  uint8_t macArray[6];
  macStringToByteArray(inputMac, macArray);
  for (int i = 0; i < 6; i++) {
    singleFollowerDev[i] = macArray[i];
  }
  esp_err_t result = esp_now_send(macArray, (uint8_t*)&espNowMessage, sizeof(struct_message));

  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = (result == ESP_OK ? 8 : 7);
  jsonInfoHttp["megs"] = (result == ESP_OK ? "sent with success." : "error sending the data.");

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void espNowSingleDevFlowCtrl() {
  espNowMessage.base = radB;
  espNowMessage.shoulder = radS;
  espNowMessage.elbow = radE;
  espNowMessage.hand = radG;

  esp_err_t result =
      esp_now_send(singleFollowerDev, (uint8_t*)&espNowMessage, sizeof(struct_message));

  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = (result == ESP_OK ? 8 : 7);
  jsonInfoHttp["megs"] = (result == ESP_OK ? "sent with success." : "error sending the data.");

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void espNowGroupDevsFlowCtrl() {
  espNowMessage.base = radB;
  espNowMessage.shoulder = radS;
  espNowMessage.elbow = radE;
  espNowMessage.hand = radG;

  esp_err_t result = esp_now_send(0, (uint8_t*)&espNowMessage, sizeof(struct_message));
  jsonInfoHttp.clear();
  jsonInfoHttp["T"] = CMD_ESP_NOW_SEND;
  jsonInfoHttp["status"] = (result == ESP_OK ? 8 : 7);
  jsonInfoHttp["megs"] = (result == ESP_OK ? "sent with success." : "error sending the data.");

  String getInfoJsonString;
  serializeJson(jsonInfoHttp, getInfoJsonString);
  Serial.println(getInfoJsonString);
}

void changeBroadcastMode(bool inputMode, String inputMac) {
  ctrlByBroadcast = inputMode;

  jsonInfoHttp.clear();
  jsonInfoHttp["mode"] = inputMode;

  uint8_t macArray[6];
  macStringToByteArray(inputMac, macArray);
  for (int i = 0; i < 6; i++) {
    mac_whitelist_broadcast[i] = macArray[i];
  }

  if (InfoPrint == 1) {
    if (ctrlByBroadcast) {
      Serial.println("it can be ctrl by esp-now broadcast cmd.");
      jsonInfoHttp["info"] = "it can be ctrl by esp-now broadcast cmd.";
      jsonInfoHttp["leader mac"] = inputMac;
    } else {
      Serial.println("it won't be ctrl by esp-now broadcast cmd.");
      jsonInfoHttp["info"] = "it won't be ctrl by esp-now broadcast cmd, leader mac: " + inputMac;
    }
  }
}
#include "net_page.h"

// Create AsyncWebServer object on port 80
WebServer server(80);

void handleRoot() {
  server.send(200, "text/html", index_html); //Send web page
}

// Phones probe these URLs and drop the Wi-Fi if the probe fails. Answering
// them keeps the phone on this access point so http://192.168.4.1 loads.
void handlePhoneProbe() {
  String path = server.uri();
  path.toLowerCase();
  if (path.indexOf("hotspot-detect") >= 0 || path.indexOf("success.html") >= 0) {
    server.send(200, "text/html",
                "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
    return;
  }
  if (path.indexOf("connecttest") >= 0 || path.indexOf("ncsi") >= 0) {
    server.send(200, "text/plain", "Microsoft Connect Test");
    return;
  }
  server.send(204, "text/plain", "");
}

void handleNotFound() {
  String path = server.uri();
  path.toLowerCase();
  if (path.indexOf("generate_204") >= 0 || path.indexOf("gen_204") >= 0 ||
      path.indexOf("hotspot-detect") >= 0 || path.indexOf("success.html") >= 0 ||
      path.indexOf("connecttest") >= 0 || path.indexOf("ncsi") >= 0) {
    handlePhoneProbe();
    return;
  }
  handleRoot();
}

void webCtrlServer() {
  server.on("/", handleRoot);
  server.onNotFound(handleNotFound);

  server.on("/js", []() {
    String jsonCmdWebString = server.arg(0);
    deserializeJson(jsonCmdReceive, jsonCmdWebString);
    jsonCmdReceiveHandler();
    serializeJson(jsonInfoHttp, jsonFeedbackWeb);
    server.send(200, "text/plane", jsonFeedbackWeb);
    jsonFeedbackWeb = "";
    jsonInfoHttp.clear();
    jsonCmdReceive.clear();
  });

  // Start server
  server.begin();
  Serial.println("Server Starts.");
}

void initHttpWebServer() {
  webCtrlServer();
}

void linkInit() {
  uiBoot("WiFi init", "WiFi init.", false);
  initWifi();

  uiBoot("http & web init", "http & web init.", false);
  initHttpWebServer();

  uiBoot("ESP-NOW init", "ESP-NOW init.", false);
  initEspNow();
  // ESP-NOW startup can put the radio back into modem sleep.
  if (WIFI_CURRENT_MODE == 1 || WIFI_CURRENT_MODE == 3) {
    esp_wifi_set_ps(WIFI_PS_NONE);
  }
}

void linkShowIdentity() {
  uiBoot("UGV started", "UGV started.", false);
  getThisDevMacAddress();
  updateOledWifiInfo();
}
