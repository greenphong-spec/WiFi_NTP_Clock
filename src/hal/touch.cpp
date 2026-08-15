#include "touch.h"
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "../config.h"

static SPIClass touchSPI(HSPI);

// Deliberately constructed WITHOUT the IRQ pin. PENIRQ on this panel sits
// asserted even untouched (idle leakage), so the library's IRQ-gated update()
// is not a trustworthy signal here. With no tirq the library polls the chip
// over SPI on every call, which is reliable.
static XPT2046_Touchscreen ts(TOUCH_CS);

void initTouch() {
  touchSPI.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSPI);
  ts.setRotation(1);
}

uint16_t touchPressure() {
  return ts.getPoint().z;
}

bool isTouched() {
  static bool last = false;
  bool current = touchPressure() >= TOUCH_Z_MIN;
  bool risingEdge = current && !last;
  last = current;
  return risingEdge;
}
