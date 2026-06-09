#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "hal/display.h"
#include "hal/touch.h"
#include "net/wifi_ntp.h"
#include "faces/digital.h"
#include "faces/analog.h"

enum ClockMode { MODE_DIGITAL, MODE_ANALOG };
static ClockMode clockMode = MODE_DIGITAL;

void switchMode() {
  clockMode = (clockMode == MODE_DIGITAL) ? MODE_ANALOG : MODE_DIGITAL;
  if (clockMode == MODE_DIGITAL)
    tft.fillScreen(TFT_BLACK);
  else
    initAnalogFace();
  Serial.println(clockMode == MODE_DIGITAL ? "Mode: DIGITAL" : "Mode: ANALOG");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  initDisplay();
  initTouch();
  connectWiFi();
  syncNTP();
}

void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    delay(500);
    return;
  }

  if (isTouched()) switchMode();

  if (clockMode == MODE_DIGITAL)
    drawDigital(timeinfo);
  else
    drawAnalog(timeinfo);

  delay(250);
}
