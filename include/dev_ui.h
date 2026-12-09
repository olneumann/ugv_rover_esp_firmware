#pragma once
// dev_ui.h — OLED and headlights. uiInit() / uiBoot() / uiShowMac().

#include <Adafruit_SSD1306.h>

// <<<<<<<<<<=== === ===SSD1306: 0x3C=== === ===>>>>>>>>>>
// 0.91inch OLED
bool screenDefaultMode = true;

unsigned long currentTimeMillis = millis();
unsigned long lastTimeMillis = millis();

// default
String screenLine_0;
String screenLine_1;
String screenLine_2;
String screenLine_3;

// custom
String customLine_0;
String customLine_1;
String customLine_2;
String customLine_3;

// Pi address sent by the bridge. Empty keeps the ESP Wi-Fi page up.
String hostIface;
String hostIp;
bool oledShowHost = false;
unsigned long oledPageMs = 0;
const unsigned long OLED_PAGE_MS = 5000;

// #include <Adafruit_SSD1306.h>
#define SCREEN_WIDTH   128  // OLED display width, in pixels
#define SCREEN_HEIGHT  32   // OLED display height, in pixels
#define OLED_RESET     -1   // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledReady = false;

// init oled ctrl functions.
void init_oled() {
  Wire.beginTransmission(SCREEN_ADDRESS);
  if (Wire.endTransmission() != 0) {
    oledReady = false;
    Serial.println(F("SSD1306 not connected"));
    return;
  }
  // periphBegin false: Wire is already started on GPIO 32/33.
  // A second begin() is ignored once the bus is up, but skip it anyway.
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS, true, false);
  if (!oledReady) {
    Serial.println(F("SSD1306 not connected"));
    return;
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.display();
}

// Updata all data and flash the screen.
void oled_update() {
  if (!oledReady) {
    return;
  }
  display.clearDisplay();
  display.setCursor(0, 0);

  if (screenDefaultMode && oledShowHost && hostIp.length() > 0) {
    if (hostIface.length() > 0) {
      display.println(String("RPi ") + hostIface);
    } else {
      display.println("RPi");
    }
    display.println(hostIp);
    display.println(screenLine_2);
    display.println(screenLine_3);
  } else {
    display.println(screenLine_0);
    display.println(screenLine_1);
    display.println(screenLine_2);
    display.println(screenLine_3);
  }

  display.display();
}

// Alternate the ESP Wi-Fi page and the Pi address page.
void oledPagePoll() {
  if (!screenDefaultMode || hostIp.length() == 0) {
    return;
  }
  unsigned long now = millis();
  if (now - oledPageMs < OLED_PAGE_MS) {
    return;
  }
  oledShowHost = !oledShowHost;
  oledPageMs = now;
  oled_update();
}

// Store the Pi address. An empty ip clears it and stays on the ESP page.
// A repeat of the same address does not restart the page timer.
void setOledHost(const char* ipText, const char* ifaceText) {
  String ip = ipText ? String(ipText) : String();
  String iface = ifaceText ? String(ifaceText) : String();
  ip.trim();
  iface.trim();
  if (ip.length() > 15) {
    ip.remove(15);
  }
  if (iface.length() > 16) {
    iface.remove(16);
  }
  bool changed = ip != hostIp || iface != hostIface;
  hostIp = ip;
  hostIface = iface;
  if (hostIp.length() == 0) {
    oledShowHost = false;
  } else if (changed) {
    oledShowHost = true;
    oledPageMs = millis();
  }
  if (changed && screenDefaultMode) {
    oled_update();
  }
}

// dev info update on oled.
void oledInfoUpdate() {
  currentTimeMillis = millis();
  if (currentTimeMillis - lastTimeMillis > 10000) {
    inaDataUpdate();
    lastTimeMillis = currentTimeMillis;
  } else {
    return;
  }
  if (!screenDefaultMode) {
    return;
  }

  screenLine_3 = "V:" + String(loadVoltage_V) + " s " + String(mainType) + String(moduleType);
  oled_update();
}

// oled ctrl.
void oledCtrl(byte inputLineNum, String inputMegs) {
  if (!oledReady) {
    return;
  }
  screenDefaultMode = false;
  switch (inputLineNum) {
    case 0:
      customLine_0 = inputMegs;
      break;
    case 1:
      customLine_1 = inputMegs;
      break;
    case 2:
      customLine_2 = inputMegs;
      break;
    case 3:
      customLine_3 = inputMegs;
      break;
  }
  display.clearDisplay();
  display.setCursor(0, 0);

  display.println(customLine_0);
  display.println(customLine_1);
  display.println(customLine_2);
  display.println(customLine_3);

  display.display();
}

// set oled as default.
void setOledDefault() {
  screenDefaultMode = true;
  inaDataUpdate();
  screenLine_3 = "V:" + String(loadVoltage_V);
  oled_update();
  lastTimeMillis = currentTimeMillis;
}
void led_pin_init() {
  ledcAttach(IO4_PIN, FREQ, ANALOG_WRITE_BITS);
  ledcAttach(IO5_PIN, FREQ, ANALOG_WRITE_BITS);
}

void led_pwm_ctrl(int io4Input, int io5Input) {
  ledcWrite(IO4_PIN, constrain(io4Input, 0, 255));
  ledcWrite(IO5_PIN, constrain(io5Input, 0, 255));
}
void uiBoot(const char* oledLine, const char* serialLine, bool promoteLine) {
  if (promoteLine) {
    screenLine_2 = screenLine_3;
  }
  screenLine_3 = oledLine;
  oled_update();
  if (serialLine != nullptr && InfoPrint == 1) {
    Serial.println(serialLine);
  }
}

void uiInit() {
  init_oled();
  screenLine_0 = "ugv_base_ros.git";
  screenLine_1 = "version: 0.96";
  screenLine_2 = "starting...";
  screenLine_3 = "";
  oled_update();

  delay(1200);

  // functions for IMU.
  // imu_init();

  // functions for the leds on ugv.
  led_pin_init();
}

String macToString(uint8_t mac[6]);
extern uint8_t thisDevMac[6];

void uiShowMac() {
  screenLine_2 = String("MAC:") + macToString(thisDevMac);
  oled_update();
  led_pwm_ctrl(0, 0);
}
