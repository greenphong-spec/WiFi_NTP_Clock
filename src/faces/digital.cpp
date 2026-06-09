#include "digital.h"
#include "../hal/display.h"
#include "../config.h"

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
