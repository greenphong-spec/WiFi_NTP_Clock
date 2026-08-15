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
  initDisplay();
  initTouch();
  connectWiFi();
  startNTP();
  Serial.printf("[boot] setup() done at %lu ms\n", millis());
}

void loop() {
  static uint32_t lastDraw = 0;
  static bool timeReady = false;

  // Polled every 20ms rather than once per redraw — at a 250ms cadence a
  // quick tap lands between samples and is lost.
  if (isTouched()) {
    Serial.printf("touch z=%u\n", touchPressure());
    switchMode();
  }

  uint32_t now = millis();
  if (now - lastDraw >= 250) {
    lastDraw = now;

    struct tm timeinfo;
    // Timeout 0 = poll once and return. The default is 5000ms, which would
    // stall the touch loop for five seconds on every pass before NTP lands.
    if (getLocalTime(&timeinfo, 0)) {
      if (!timeReady) {
        timeReady = true;
        Serial.printf("[boot] first valid time at %lu ms\n", now);
        tft.fillScreen(TFT_BLACK);
        if (clockMode == MODE_ANALOG) initAnalogFace();
      }
      if (clockMode == MODE_DIGITAL)
        drawDigital(timeinfo);
      else
        drawAnalog(timeinfo);
    }
  }

  delay(20);
}
