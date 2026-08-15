#include "wifi_ntp.h"
#include <WiFi.h>
#include <time.h>
#include <Arduino.h>
#include "../config.h"
#include "../hal/display.h"

void connectWiFi() {
  uint32_t start = millis();

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Connecting WiFi...", CX, CY, 2);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);   // modem sleep adds latency to the NTP round trip
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  // 50ms granularity: at the old 250ms we could overshoot the actual
  // association by a fifth of a second for no reason.
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    delay(50);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[boot] WiFi OK in %lu ms, IP: %s\n",
                  millis() - start, WiFi.localIP().toString().c_str());
  } else {
    Serial.printf("[boot] WiFi FAILED after %lu ms — check SSID/PASS\n",
                  millis() - start);
  }
}

void startNTP() {
  // Fire and forget. SNTP runs in the background and sets the system clock
  // when the first reply lands; loop() picks it up on its next pass.
  //
  // The old syncNTP() blocked here instead, and getLocalTime()'s default
  // timeout is 5000ms — with its extra delay(500) that cost 5.5s per failed
  // attempt, up to 20 attempts. Measured startup was ~62s of dead screen.
  configTzTime(TZ_INFO, NTP_SERVER, NTP_SERVER2, NTP_SERVER3);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Syncing time...", CX, CY, 2);
}
