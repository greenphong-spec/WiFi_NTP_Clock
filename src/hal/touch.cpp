#include "touch.h"
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "../config.h"

static SPIClass touchSPI(HSPI);
static XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

void initTouch() {
  touchSPI.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);
}

bool isTouched() {
  static bool last = false;
  bool current = ts.touched();
  bool risingEdge = current && !last;
  last = current;
  return risingEdge;
}
