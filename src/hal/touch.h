#pragma once
#include <stdint.h>

void initTouch();

// Raw pressure from the last read; ~590 idle, ~2600 pressed on this panel.
uint16_t touchPressure();

// True once per press, on the transition from released to pressed.
bool isTouched();
