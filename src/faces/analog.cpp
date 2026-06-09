#include "analog.h"
#include "../hal/display.h"
#include "../config.h"
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static int16_t pHrX, pHrY, pMinX, pMinY, pSecX, pSecY;
static bool firstDraw = true;

static void calcHand(float angleDeg, int len, int16_t &x, int16_t &y) {
  float rad = (angleDeg - 90.0f) * M_PI / 180.0f;
  x = CX + (int16_t)roundf(len * cosf(rad));
  y = CY + (int16_t)roundf(len * sinf(rad));
}

static void drawThickLine(int x0, int y0, int x1, int y1, uint32_t color, int w) {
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

static void drawHourMarkers() {
  for (int i = 0; i < 12; i++) {
    float rad = (i * 30.0f - 90.0f) * M_PI / 180.0f;
    int x1 = CX + (int)((CLOCK_R - 10) * cosf(rad));
    int y1 = CY + (int)((CLOCK_R - 10) * sinf(rad));
    int x2 = CX + (int)((CLOCK_R - 2)  * cosf(rad));
    int y2 = CY + (int)((CLOCK_R - 2)  * sinf(rad));
    tft.drawLine(x1, y1, x2, y2, TFT_WHITE);
  }
}

void initAnalogFace() {
  firstDraw = true;
  tft.fillScreen(TFT_BLACK);
  tft.drawCircle(CX, CY, CLOCK_R,     TFT_WHITE);
  tft.drawCircle(CX, CY, CLOCK_R - 1, TFT_DARKGREY);
  drawHourMarkers();
  tft.fillCircle(CX, CY, 4, TFT_WHITE);
}

void drawAnalog(struct tm &t) {
  float secAngle = t.tm_sec * 6.0f;
  float minAngle = t.tm_min * 6.0f + t.tm_sec * 0.1f;
  float hrAngle  = (t.tm_hour % 12) * 30.0f + t.tm_min * 0.5f;

  int16_t hrX, hrY, minX, minY, secX, secY;
  calcHand(hrAngle,  HR_LEN,  hrX,  hrY);
  calcHand(minAngle, MIN_LEN, minX, minY);
  calcHand(secAngle, SEC_LEN, secX, secY);

  if (!firstDraw) {
    drawThickLine(CX, CY, pHrX,  pHrY,  TFT_BLACK, 5);
    drawThickLine(CX, CY, pMinX, pMinY, TFT_BLACK, 3);
    tft.drawLine (CX, CY, pSecX, pSecY, TFT_BLACK);
    drawHourMarkers();
    tft.fillCircle(CX, CY, 4, TFT_WHITE);
  }

  drawThickLine(CX, CY, hrX,  hrY,  TFT_WHITE, 5);
  drawThickLine(CX, CY, minX, minY, TFT_CYAN,  3);
  tft.drawLine (CX, CY, secX, secY, TFT_RED);
  tft.fillCircle(CX, CY, 3, TFT_RED);

  pHrX = hrX;   pHrY = hrY;
  pMinX = minX; pMinY = minY;
  pSecX = secX; pSecY = secY;
  firstDraw = false;
}
