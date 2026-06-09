#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include <time.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// ---- WiFi credentials ----
const char* WIFI_SSID = "Phong Linh";
const char* WIFI_PASS = "11012022";

// ---- NTP / timezone ----
const char* NTP_SERVER = "pool.ntp.org";
const char* TZ_INFO    = "ICT-7";

TFT_eSPI tft = TFT_eSPI();

// Touch on separate HSPI bus (2-USB CYD variant)
#define TOUCH_SCLK 25
#define TOUCH_MISO 39
#define TOUCH_MOSI 32
#define TOUCH_CS   33
#define TOUCH_IRQ  36
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

enum ClockMode { MODE_DIGITAL, MODE_ANALOG };
ClockMode clockMode = MODE_DIGITAL;
bool lastTouched    = false;
bool firstDraw      = true;

// Screen dims at rotation=1 (landscape): 320 x 240
const int CX = 160, CY = 120;

// Analog clock geometry
const int CLOCK_R = 108;
const int HR_LEN  = 55;
const int MIN_LEN = 80;
const int SEC_LEN = 95;

// Previous hand endpoints (for erasing)
int16_t pHrX, pHrY, pMinX, pMinY, pSecX, pSecY;

// ---- Helpers ----

void calcHand(float angleDeg, int len, int16_t &x, int16_t &y) {
  float rad = (angleDeg - 90.0f) * M_PI / 180.0f;
  x = CX + (int16_t)roundf(len * cosf(rad));
  y = CY + (int16_t)roundf(len * sinf(rad));
}

void drawThickLine(int x0, int y0, int x1, int y1, uint32_t color, int w) {
  float dx = x1 - x0, dy = y1 - y0;
  float len = sqrtf(dx * dx + dy * dy);
  if (len < 1) return;
  float nx = -dy / len, ny = dx / len;
  for (int i = -(w / 2); i <= w / 2; i++) {
    tft.drawLine(
      x0 + (int)roundf(i * nx), y0 + (int)roundf(i * ny),
      x1 + (int)roundf(i * nx), y1 + (int)roundf(i * ny),
      color
    );
  }
}

void drawHourMarkers() {
  for (int i = 0; i < 12; i++) {
    float rad = (i * 30.0f - 90.0f) * M_PI / 180.0f;
    int x1 = CX + (int)((CLOCK_R - 10) * cosf(rad));
    int y1 = CY + (int)((CLOCK_R - 10) * sinf(rad));
    int x2 = CX + (int)((CLOCK_R - 2)  * cosf(rad));
    int y2 = CY + (int)((CLOCK_R - 2)  * sinf(rad));
    tft.drawLine(x1, y1, x2, y2, TFT_WHITE);
  }
}

void drawClockFace() {
  tft.fillScreen(TFT_BLACK);
  tft.drawCircle(CX, CY, CLOCK_R,     TFT_WHITE);
  tft.drawCircle(CX, CY, CLOCK_R - 1, TFT_DARKGREY);
  drawHourMarkers();
  tft.fillCircle(CX, CY, 4, TFT_WHITE);
}

// ---- Clock draw routines ----

void drawAnalog(struct tm &t) {
  float secAngle = t.tm_sec * 6.0f;
  float minAngle = t.tm_min * 6.0f + t.tm_sec * 0.1f;
  float hrAngle  = (t.tm_hour % 12) * 30.0f + t.tm_min * 0.5f;

  int16_t hrX, hrY, minX, minY, secX, secY;
  calcHand(hrAngle,  HR_LEN,  hrX,  hrY);
  calcHand(minAngle, MIN_LEN, minX, minY);
  calcHand(secAngle, SEC_LEN, secX, secY);

  if (!firstDraw) {
    // Erase old hands
    drawThickLine(CX, CY, pHrX,  pHrY,  TFT_BLACK, 5);
    drawThickLine(CX, CY, pMinX, pMinY, TFT_BLACK, 3);
    tft.drawLine (CX, CY, pSecX, pSecY, TFT_BLACK);
    // Restore any clock face elements overwritten by erase
    drawHourMarkers();
    tft.fillCircle(CX, CY, 4, TFT_WHITE);
  }

  // Draw new hands: hour (back) → minute → second (front)
  drawThickLine(CX, CY, hrX,  hrY,  TFT_WHITE, 5);
  drawThickLine(CX, CY, minX, minY, TFT_CYAN,  3);
  tft.drawLine (CX, CY, secX, secY, TFT_RED);
  tft.fillCircle(CX, CY, 3, TFT_RED);  // center cap

  pHrX = hrX;   pHrY = hrY;
  pMinX = minX; pMinY = minY;
  pSecX = secX; pSecY = secY;
  firstDraw = false;
}

void drawDigital(struct tm &t) {
  char timeStr[9];
  char dateStr[32];
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &t);
  strftime(dateStr, sizeof(dateStr), "%a  %d %b %Y", &t);

  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextPadding(tft.textWidth("00:00:00", 7));
  tft.drawString(timeStr, CX, CY - 20, 7);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextPadding(tft.textWidth("Wed  00 Sep 0000", 4));
  tft.drawString(dateStr, CX, CY + 40, 4);
}

// ---- Mode switching ----

void switchMode() {
  clockMode = (clockMode == MODE_DIGITAL) ? MODE_ANALOG : MODE_DIGITAL;
  firstDraw = true;
  if (clockMode == MODE_DIGITAL)
    tft.fillScreen(TFT_BLACK);
  else
    drawClockFace();
  Serial.println(clockMode == MODE_DIGITAL ? "Mode: DIGITAL" : "Mode: ANALOG");

}

// ---- WiFi ----

void connectWiFi() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Connecting WiFi...", CX, CY, 2);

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

// ---- Arduino entry points ----

void setup() {
  Serial.begin(115200);
  delay(200);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  touchSPI.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);

  connectWiFi();
  configTzTime(TZ_INFO, NTP_SERVER);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Syncing time...", CX, CY, 2);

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

  // Tap anywhere to cycle between DIGITAL and ANALOG
  bool touched = ts.touched();
  if (touched && !lastTouched) switchMode();
  lastTouched = touched;

  if (clockMode == MODE_DIGITAL)
    drawDigital(timeinfo);
  else
    drawAnalog(timeinfo);

  delay(250);
}
