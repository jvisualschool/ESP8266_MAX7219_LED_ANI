/*
 * ESP8266 NodeMCU v2 + MAX7219 (8x8 x 4)
 * HARDWARE TYPE DETECTOR MODE
 */

#include <MD_MAX72xx.h>
#include <Wire.h>
#include "SSD1306Wire.h"

// Pin Configuration
#define CLK_PIN   D4
#define DATA_PIN  D7
#define CS_PIN    D8
#define MAX_DEVICES 4

#define OLED_SDA  D5
#define OLED_SCL  D6

// OLED Object
SSD1306Wire oled(0x3c, OLED_SDA, OLED_SCL);

// Hardware Type List
MD_MAX72XX::moduleType_t hwTypes[] = {
  MD_MAX72XX::FC16_HW,
  MD_MAX72XX::GENERIC_HW,
  MD_MAX72XX::ICSTATION_HW,
  MD_MAX72XX::PAROLA_HW
};
const char* hwTypeNames[] = {"FC16_HW", "GENERIC_HW", "ICSTATION_HW", "PAROLA_HW"};

int currentHwIdx = 0;
uint32_t lastHwSwitch = 0;
MD_MAX72XX *mx = nullptr; // Pointer for dynamic recreation

void initMX(MD_MAX72XX::moduleType_t type) {
  if (mx != nullptr) delete mx; 
  mx = new MD_MAX72XX(type, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
  mx->begin();
  mx->control(MD_MAX72XX::INTENSITY, 1); // Very low intensity for safety
  mx->clear();
}

void updateOLEDInfo() {
  oled.clear();
  oled.setFont(ArialMT_Plain_16);
  oled.setTextAlignment(TEXT_ALIGN_CENTER);
  oled.drawString(64, 0, "HW TESTER");
  oled.drawHorizontalLine(0, 18, 128);
  
  oled.setFont(ArialMT_Plain_10);
  oled.drawString(64, 22, "Current Type:");
  
  oled.setFont(ArialMT_Plain_16);
  oled.drawString(64, 35, hwTypeNames[currentHwIdx]);
  
  long remaining = 10 - (millis() - lastHwSwitch) / 1000;
  if (remaining < 0) remaining = 0;
  oled.setFont(ArialMT_Plain_10);
  oled.drawString(64, 54, "Auto-switch in: " + String(remaining) + "s");
  oled.display();
}

void setup() {
  Serial.begin(115200);
  oled.init();
  oled.flipScreenVertically();
  
  initMX(hwTypes[currentHwIdx]);
  lastHwSwitch = millis();
}

void loop() {
  uint32_t now = millis();
  
  // Switch every 10 seconds
  if (now - lastHwSwitch > 10000) {
    currentHwIdx = (currentHwIdx + 1) % 4;
    initMX(hwTypes[currentHwIdx]);
    lastHwSwitch = now;
  }

  // Animation: Moving diagonal line
  static uint32_t lastAni = 0;
  static int offset = 0;
  if (now - lastAni > 100) {
    mx->clear();
    for(int x=0; x<32; x++) mx->setPoint((x+offset)%8, x, true);
    mx->update();
    offset++;
    lastAni = now;
  }

  updateOLEDInfo();
}
