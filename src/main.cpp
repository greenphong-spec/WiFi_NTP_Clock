#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <time.h>

// ---- WiFi credentials (FILL THESE IN) ----
const char* WIFI_SSID = "Phong Linh";
const char* WIFI_PASS = "11012022";

// ---- NTP / timezone ----
// Ho Chi Minh City = Indochina Time, UTC+7, no daylight saving.
const char* NTP_SERVER = "pool.ntp.org";
const char* TZ_INFO    = "ICT-7";

TFT_eSPI tft = TFT_eSPI();

void connectWiFi() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Connecting WiFi...", tft.width() / 2, tft.height() / 2, 2);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi OK, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi FAILED — check SSID/PASS");
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  tft.init();
  tft.setRotation(1);   // landscape. If upside-down, change to 3.
  tft.fillScreen(TFT_BLACK);

  connectWiFi();

  // Kick off NTP sync with timezone applied.
  configTzTime(TZ_INFO, NTP_SERVER);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Syncing time...", tft.width() / 2, tft.height() / 2, 2);

  struct tm timeinfo;
  int tries = 0;
  while (!getLocalTime(&timeinfo) && tries < 20) {
    delay(500);
    Serial.print("t");
    tries++;
  }
  Serial.println();
  tft.fillScreen(TFT_BLACK);
}

void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    delay(500);
    return;
  }

  char timeStr[9];
  char dateStr[32];
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
  strftime(dateStr, sizeof(dateStr), "%a  %d %b %Y", &timeinfo);

  // Big clock (Font 7 = 7-segment look, digits + colon only)
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextPadding(tft.textWidth("00:00:00", 7));
  tft.drawString(timeStr, tft.width() / 2, tft.height() / 2 - 20, 7);

  // Date below
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextPadding(tft.textWidth("Wed  00 Sep 0000", 4));
  tft.drawString(dateStr, tft.width() / 2, tft.height() / 2 + 40, 4);

  delay(250);
}
